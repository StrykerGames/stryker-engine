#include "stk_sparks.h"

#include <math.h>
#include <stddef.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include "stk_units.h"

#define GRAVITY_FEET_PER_SECOND 32.2f /* Gained every second. */

/* Speed left after a bounce. */
#define BOUNCE_UP_KEPT 0.4f
#define BOUNCE_ALONG_KEPT 0.7f

/* Sparks nearer to the camera than this are not drawn, because they would fill the view. */
#define HIDDEN_FEET 3.0f

/* Distant sparks are kept at least this wide, as a part of their distance, so they do not flicker between pixels. */
#define LEAST_WIDTH_PART 0.002f

typedef struct SparkVertex {
    StkVec3 position; /* Already measured from the camera. */
    float across;     /* -1 to 1 over the width of the streak. */
    float along;      /* 0 at the tail, 1 at the spark itself. */
    StkVec3 color;
} SparkVertex;

static const char *vertex_shader_source =
    "#version 330 core\n"
    "layout(location = 0) in vec3 position;\n"
    "layout(location = 1) in vec2 place;\n"
    "layout(location = 2) in vec3 color;\n"
    "uniform mat4 camera_to_window;\n"
    "out vec2 streak_place;\n"
    "out vec3 streak_color;\n"
    "void main()\n"
    "{\n"
    "    gl_Position = camera_to_window * vec4(position, 1.0);\n"
    "    streak_place = place;\n"
    "    streak_color = color;\n"
    "}\n";

/* Brightest along the middle and at the front. */
static const char *fragment_shader_source =
    "#version 330 core\n"
    "in vec2 streak_place;\n"
    "in vec3 streak_color;\n"
    "out vec4 pixel_color;\n"
    "void main()\n"
    "{\n"
    "    float brightness = (1.0 - streak_place.x * streak_place.x) * streak_place.y;\n"
    "    pixel_color = vec4(streak_color * brightness, 1.0);\n"
    "}\n";

/* Only these are needed beyond what the core offers and OpenGL 1.1 includes. */
static PFNGLBINDVERTEXARRAYPROC glBindVertexArray;
static PFNGLBINDBUFFERPROC glBindBuffer;
static PFNGLBUFFERDATAPROC glBufferData;
static PFNGLUSEPROGRAMPROC glUseProgram;
static PFNGLBLENDEQUATIONPROC glBlendEquation;

bool stk_sparks_start(StkSparks *sparks, StkOpenGLLookup find_function, StkError *error)
{
    *sparks = (StkSparks){ 0 };

    glBindVertexArray = (PFNGLBINDVERTEXARRAYPROC)find_function("glBindVertexArray");
    glBindBuffer = (PFNGLBINDBUFFERPROC)find_function("glBindBuffer");
    glBufferData = (PFNGLBUFFERDATAPROC)find_function("glBufferData");
    glUseProgram = (PFNGLUSEPROGRAMPROC)find_function("glUseProgram");
    glBlendEquation = (PFNGLBLENDEQUATIONPROC)find_function("glBlendEquation");
    if (glBindVertexArray == NULL || glBindBuffer == NULL || glBufferData == NULL || glUseProgram == NULL
        || glBlendEquation == NULL) {
        stk_error_set(error, "An OpenGL function needed for sparks is missing");
        return false;
    }

    if (!stk_shader_create(&sparks->shader, vertex_shader_source, fragment_shader_source, error)) {
        return false;
    }
    sparks->camera_to_window_location = stk_shader_find_value(&sparks->shader, "camera_to_window");

    const StkVertexField fields[] = {
        { .location = 0, .number_count = 3, .offset = offsetof(SparkVertex, position) },
        { .location = 1, .number_count = 2, .offset = offsetof(SparkVertex, across) },
        { .location = 2, .number_count = 3, .offset = offsetof(SparkVertex, color) },
    };
    const StkVertexLayout layout = { fields, sizeof fields / sizeof fields[0], sizeof(SparkVertex) };
    sparks->mesh = stk_mesh_create(STK_MESH_TRIANGLES, NULL, 0, &layout); /* Empty until the first draw. */
    return true;
}

void stk_sparks_stop(StkSparks *sparks)
{
    stk_mesh_delete(&sparks->mesh);
    stk_shader_delete(&sparks->shader);
}

/* A random value between the two. */
static float random_between(StkSparks *sparks, float low, float high)
{
    sparks->random = sparks->random * 1664525u + 1013904223u;
    return stk_blend(low, high, (float)(sparks->random >> 16) / 65535.0f);
}

void stk_sparks_add(StkSparks *sparks, const StkSparkSettings *settings, StkVec3 from, StkVec3 to, StkVec3 velocity,
                    int count)
{
    float spread = stk_mph_to_metres_per_second(settings->spread_mph);

    for (int i = 0; i < count; i++) {
        StkVec3 extra = {
            random_between(sparks, -spread, spread),
            random_between(sparks, -spread * 0.5f, spread), /* More fly up than down. */
            random_between(sparks, -spread, spread),
        };
        sparks->sparks[sparks->next_spark] = (StkSpark){
            .position = stk_vec3_blend(from, to, random_between(sparks, 0.0f, 1.0f)),
            .velocity = stk_vec3_add(stk_vec3_multiply(velocity, random_between(sparks, 0.6f, 1.0f)), extra),
            .life = settings->life_seconds * random_between(sparks, 1.0f / 3.0f, 1.0f),
        };
        sparks->next_spark = (sparks->next_spark + 1) % STK_SPARKS_MAX;
    }
}

void stk_sparks_update(StkSparks *sparks, const StkSparkSettings *settings, float seconds)
{
    float fall = stk_feet_to_metres(GRAVITY_FEET_PER_SECOND) * seconds;
    float ground = stk_feet_to_metres(settings->ground_feet);

    for (int i = 0; i < STK_SPARKS_MAX; i++) {
        StkSpark *spark = &sparks->sparks[i];
        if (spark->life <= 0.0f) {
            continue;
        }
        spark->age += seconds;
        if (spark->age >= spark->life) {
            spark->life = 0.0f;
            continue;
        }

        spark->velocity.y -= fall;
        spark->position = stk_vec3_add(spark->position, stk_vec3_multiply(spark->velocity, seconds));
        if (spark->position.y < ground && spark->velocity.y < 0.0f) {
            spark->position.y = ground;
            spark->velocity.x *= BOUNCE_ALONG_KEPT;
            spark->velocity.y *= -BOUNCE_UP_KEPT;
            spark->velocity.z *= BOUNCE_ALONG_KEPT;
        }
    }
}

/* last_row is 1 for a position, and 0 for a direction, which only turns. */
static StkVec3 change_view(const StkMat4 *matrix, StkVec3 v, float last_row)
{
    const float *m = matrix->m;
    return (StkVec3){
        m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12] * last_row,
        m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13] * last_row,
        m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14] * last_row,
    };
}

void stk_sparks_draw(const StkSparks *sparks, const StkSparkSettings *settings, StkMat4 world_to_camera,
                     StkMat4 camera_to_window, float seconds_ago)
{
    static const float corners[6][2] = { { -1, 0 }, { 1, 0 }, { 1, 1 }, { -1, 0 }, { 1, 1 }, { -1, 1 } };
    SparkVertex vertices[STK_SPARKS_MAX * 6];
    int count = 0;

    for (int i = 0; i < STK_SPARKS_MAX; i++) {
        const StkSpark *spark = &sparks->sparks[i];
        float age = spark->age - seconds_ago;
        if (spark->life <= 0.0f || age <= 0.0f) {
            continue;
        }

        /* The camera looks along negative z. A new streak only reaches back to where the spark began. */
        StkVec3 velocity = change_view(&world_to_camera, spark->velocity, 0.0f);
        StkVec3 head = change_view(&world_to_camera, spark->position, 1.0f);
        head = stk_vec3_subtract(head, stk_vec3_multiply(velocity, seconds_ago));
        StkVec3 tail = stk_vec3_subtract(head, stk_vec3_multiply(velocity, fminf(settings->streak_seconds, age)));
        float nearest = -stk_feet_to_metres(HIDDEN_FEET);
        if (head.z > nearest || tail.z > nearest) {
            continue; /* Too close, or behind the camera. */
        }

        /* Widen it at right angles to both the streak and the view, so that its flat side faces the camera. */
        StkVec3 side = stk_vec3_cross(stk_vec3_subtract(head, tail), head);
        float side_length = stk_vec3_length(side);
        if (side_length <= 0.0f) {
            continue; /* Flying straight at the camera, so there is no streak to see. */
        }
        float half_width = fmaxf(stk_feet_to_metres(settings->width_feet), -head.z * LEAST_WIDTH_PART) * 0.5f;
        side = stk_vec3_multiply(side, half_width / side_length);

        float part_of_life = age / spark->life;
        StkVec3 color = stk_vec3_blend(settings->hot_color, settings->cool_color, part_of_life);
        color = stk_vec3_multiply(color, 1.0f - part_of_life * part_of_life); /* Fades mostly near the end. */

        for (int corner = 0; corner < 6; corner++) {
            float across = corners[corner][0];
            float along = corners[corner][1];
            vertices[count++] = (SparkVertex){
                .position = stk_vec3_add(along > 0.0f ? head : tail, stk_vec3_multiply(side, across)),
                .across = across,
                .along = along,
                .color = color,
            };
        }
    }
    if (count == 0) {
        return;
    }

    stk_shader_set_matrix(&sparks->shader, sparks->camera_to_window_location, camera_to_window.m);

    /* stk_graphics_draw sets everything it relies on, so nothing here has to be put back. In turn, this sets everything
       it relies on itself. */
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    /* Solid things in front hide the sparks, but sparks do not hide each other. */
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_FALSE);

    /* Add the light of the sparks to what is behind them. The order does not matter. */
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_ONE, GL_ONE);

    glBindBuffer(GL_ARRAY_BUFFER, sparks->mesh.vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)count * sizeof vertices[0]), vertices, GL_STREAM_DRAW);
    glUseProgram(sparks->shader.id);
    glBindVertexArray(sparks->mesh.vertex_array);
    glDrawArrays(sparks->mesh.shape_type, 0, count);
    glBindVertexArray(0);
}
