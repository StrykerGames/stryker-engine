#include "stk_smoke.h"

#include <math.h>
#include <stddef.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include "stk_units.h"

/* How quickly the air stops a puff. */
#define SLOWING_SECONDS 0.5f

/* Puffs appear over this time instead of popping up. */
#define APPEAR_SECONDS 0.08f

/* Puffs fade out as they get this close to the camera, so that flying through them does not hide the view. */
#define HIDDEN_FEET 5.0f
#define CLEAR_FEET 16.0f

typedef struct SmokeVertex {
    StkVec3 position; /* Already measured from the camera. */
    float across, up; /* -1 to 1 over the puff. */
    float opacity;
    float variety;
} SmokeVertex;

static const char *vertex_shader_source =
    "#version 330 core\n"
    "layout(location = 0) in vec3 position;\n"
    "layout(location = 1) in vec2 place;\n"
    "layout(location = 2) in float opacity;\n"
    "layout(location = 3) in float variety;\n"
    "uniform mat4 camera_to_window;\n"
    "out vec2 puff_place;\n"
    "out float puff_opacity;\n"
    "out float puff_variety;\n"
    "void main()\n"
    "{\n"
    "    gl_Position = camera_to_window * vec4(position, 1.0);\n"
    "    puff_place = place;\n"
    "    puff_opacity = opacity;\n"
    "    puff_variety = variety * 6.28;\n"
    "}\n";

/* A round puff, thick in the middle and gone at the edge, with a few lumps. */
static const char *fragment_shader_source =
    "#version 330 core\n"
    "in vec2 puff_place;\n"
    "in float puff_opacity;\n"
    "in float puff_variety;\n"
    "uniform vec3 color;\n"
    "out vec4 pixel_color;\n"
    "void main()\n"
    "{\n"
    "    float thickness = 1.0 - smoothstep(0.0, 1.0, length(puff_place));\n"
    "    float lumps = 0.8 + 0.2 * sin(puff_place.x * 5.0 + puff_variety)"
    " * sin(puff_place.y * 6.0 + puff_variety * 2.0);\n"
    "    pixel_color = vec4(color, puff_opacity * thickness * lumps);\n"
    "}\n";

/* Only these are needed beyond what the core offers and OpenGL 1.1 includes. */
static PFNGLBINDVERTEXARRAYPROC glBindVertexArray;
static PFNGLBINDBUFFERPROC glBindBuffer;
static PFNGLBUFFERDATAPROC glBufferData;
static PFNGLUSEPROGRAMPROC glUseProgram;
static PFNGLBLENDEQUATIONPROC glBlendEquation;

bool stk_smoke_start(StkSmoke *smoke, StkOpenGLLookup find_function, StkError *error)
{
    *smoke = (StkSmoke){ 0 };

    glBindVertexArray = (PFNGLBINDVERTEXARRAYPROC)find_function("glBindVertexArray");
    glBindBuffer = (PFNGLBINDBUFFERPROC)find_function("glBindBuffer");
    glBufferData = (PFNGLBUFFERDATAPROC)find_function("glBufferData");
    glUseProgram = (PFNGLUSEPROGRAMPROC)find_function("glUseProgram");
    glBlendEquation = (PFNGLBLENDEQUATIONPROC)find_function("glBlendEquation");
    if (glBindVertexArray == NULL || glBindBuffer == NULL || glBufferData == NULL || glUseProgram == NULL
        || glBlendEquation == NULL) {
        stk_error_set(error, "An OpenGL function needed for smoke is missing");
        return false;
    }

    if (!stk_shader_create(&smoke->shader, vertex_shader_source, fragment_shader_source, error)) {
        return false;
    }
    smoke->camera_to_window_location = stk_shader_find_value(&smoke->shader, "camera_to_window");
    smoke->color_location = stk_shader_find_value(&smoke->shader, "color");

    const StkVertexField fields[] = {
        { .location = 0, .number_count = 3, .offset = offsetof(SmokeVertex, position) },
        { .location = 1, .number_count = 2, .offset = offsetof(SmokeVertex, across) },
        { .location = 2, .number_count = 1, .offset = offsetof(SmokeVertex, opacity) },
        { .location = 3, .number_count = 1, .offset = offsetof(SmokeVertex, variety) },
    };
    const StkVertexLayout layout = { fields, sizeof fields / sizeof fields[0], sizeof(SmokeVertex) };
    smoke->mesh = stk_mesh_create(STK_MESH_TRIANGLES, NULL, 0, &layout); /* Empty until the first draw. */
    return true;
}

void stk_smoke_stop(StkSmoke *smoke)
{
    stk_mesh_delete(&smoke->mesh);
    stk_shader_delete(&smoke->shader);
}

/* A random value from 0 to 1. */
static float next_random(StkSmoke *smoke)
{
    smoke->random = smoke->random * 1664525u + 1013904223u;
    return (float)(smoke->random >> 16) / 65535.0f;
}

void stk_smoke_add(StkSmoke *smoke, StkVec3 position, StkVec3 velocity, float amount)
{
    /* Up to 3 mph each way, so the puffs spread out. */
    float spread = stk_mph_to_metres_per_second(3.0f);
    velocity.x += (next_random(smoke) * 2.0f - 1.0f) * spread;
    velocity.y += next_random(smoke) * spread;
    velocity.z += (next_random(smoke) * 2.0f - 1.0f) * spread;

    smoke->puffs[smoke->next_puff] = (StkSmokePuff){
        .position = position,
        .velocity = velocity,
        .amount = amount,
        .variety = next_random(smoke),
    };
    smoke->next_puff = (smoke->next_puff + 1) % STK_SMOKE_MAX_PUFFS;
}

void stk_smoke_update(StkSmoke *smoke, const StkSmokeSettings *settings, float seconds)
{
    float speed_kept = expf(-seconds / SLOWING_SECONDS);
    StkVec3 rise = { 0.0f, stk_mph_to_metres_per_second(settings->rise_mph) * seconds, 0.0f };

    for (int i = 0; i < STK_SMOKE_MAX_PUFFS; i++) {
        StkSmokePuff *puff = &smoke->puffs[i];
        if (puff->amount <= 0.0f) {
            continue;
        }
        puff->age += seconds;
        if (puff->age >= settings->life_seconds) {
            puff->amount = 0.0f;
            continue;
        }
        puff->velocity = stk_vec3_multiply(puff->velocity, speed_kept);
        puff->position = stk_vec3_add(stk_vec3_add(puff->position, stk_vec3_multiply(puff->velocity, seconds)), rise);
    }
}

/* 0 at from and before, 1 at to and beyond. */
static float part_between(float from, float to, float value)
{
    return fmaxf(0.0f, fminf((value - from) / (to - from), 1.0f));
}

void stk_smoke_draw(const StkSmoke *smoke, const StkSmokeSettings *settings, StkMat4 world_to_camera,
                    StkMat4 camera_to_window)
{
    static const float corners[6][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } };
    SmokeVertex vertices[STK_SMOKE_MAX_PUFFS * 6];
    int count = 0;

    for (int i = 0; i < STK_SMOKE_MAX_PUFFS; i++) {
        const StkSmokePuff *puff = &smoke->puffs[i];
        if (puff->amount <= 0.0f) {
            continue;
        }

        /* Where the puff is, measured from the camera, which looks along negative z. */
        const float *m = world_to_camera.m;
        StkVec3 p = puff->position;
        StkVec3 middle = {
            m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12],
            m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
            m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14],
        };
        float near_fade = part_between(stk_feet_to_metres(HIDDEN_FEET), stk_feet_to_metres(CLEAR_FEET), -middle.z);
        if (near_fade <= 0.0f) {
            continue; /* Too close, or behind the camera. */
        }

        float part_of_life = puff->age / settings->life_seconds;
        float size =
            stk_feet_to_metres(stk_blend(settings->start_size_feet, settings->end_size_feet, sqrtf(part_of_life)));
        size *= 0.8f + 0.4f * puff->variety;
        float fade = (1.0f - part_of_life) * part_between(0.0f, APPEAR_SECONDS, puff->age) * near_fade;

        /* A flat square that always faces the camera. */
        for (int corner = 0; corner < 6; corner++) {
            float across = corners[corner][0];
            float up = corners[corner][1];
            vertices[count++] = (SmokeVertex){
                .position = { middle.x + across * size, middle.y + up * size, middle.z },
                .across = across,
                .up = up,
                .opacity = settings->opacity * puff->amount * fade,
                .variety = puff->variety,
            };
        }
    }
    if (count == 0) {
        return;
    }

    const float color[3] = { settings->color.x, settings->color.y, settings->color.z };
    stk_shader_set_matrix(&smoke->shader, smoke->camera_to_window_location, camera_to_window.m);
    stk_shader_set_numbers(&smoke->shader, smoke->color_location, color, 3);

    /* stk_graphics_draw sets everything it relies on, so nothing here has to be put back. In turn, this sets everything
       it relies on itself. */
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    /* Solid things in front hide the smoke, but puffs do not hide each other. */
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_FALSE);

    /* Mix the smoke with what is behind it, by its opacity. */
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindBuffer(GL_ARRAY_BUFFER, smoke->mesh.vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)count * sizeof vertices[0]), vertices, GL_STREAM_DRAW);
    glUseProgram(smoke->shader.id);
    glBindVertexArray(smoke->mesh.vertex_array);
    glDrawArrays(smoke->mesh.shape_type, 0, count);
    glBindVertexArray(0);
}
