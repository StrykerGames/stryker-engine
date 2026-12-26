#include "stk_sun_light.h"

#include <math.h>
#include <stddef.h>

/* Runs once per corner. The normal is turned with the object but not moved, so it is compared
   with the sun in the world. */
static const char *vertex_shader_source =
    "#version 330 core\n"
    "layout(location = 0) in vec3 position;\n"
    "layout(location = 1) in vec3 normal;\n"
    "layout(location = 2) in vec2 texture_position;\n"
    "uniform mat4 object_to_world;\n"
    "uniform mat4 world_to_window;\n"
    "out vec3 world_position;\n"
    "out vec3 world_normal;\n"
    "out vec2 image_position;\n"
    "void main()\n"
    "{\n"
    "    gl_Position = world_to_window * object_to_world * vec4(position, 1.0);\n"
    "    world_position = (object_to_world * vec4(position, 1.0)).xyz;\n"
    "    world_normal = mat3(object_to_world) * normal;\n"
    "    image_position = texture_position;\n"
    "}\n";

/* Runs once per pixel. Blending between corners shortens the normal, so its length is made 1 again. */
static const char *fragment_shader_source =
    "#version 330 core\n"
    "in vec3 world_position;\n"
    "in vec3 world_normal;\n"
    "in vec2 image_position;\n"
    "uniform sampler2D image;\n"
    "uniform vec3 sun_direction;\n"
    "uniform vec3 sun_color;\n"
    "uniform vec3 sky_color;\n"
    "uniform vec3 camera_position;\n"
    "uniform vec3 color;\n"
    "uniform vec3 shine_color;\n"
    "uniform float sharpness;\n"
    "out vec4 pixel_color;\n"
    "void main()\n"
    "{\n"
    "    vec3 normal = normalize(world_normal);\n"
    "    float facing_sun = max(dot(normal, sun_direction), 0.0);\n"
    "    vec3 light = sky_color + sun_color * facing_sun;\n"
    "\n"
    "    // The surface shines when it faces halfway between the sun and the camera, like a mirror.\n"
    "    vec3 to_camera = normalize(camera_position - world_position);\n"
    "    float mirror = max(dot(normal, normalize(sun_direction + to_camera)), 0.0);\n"
    "    vec3 shine = sun_color * shine_color * pow(mirror, sharpness) * facing_sun;\n"
    "\n"
    "    vec4 surface = texture(image, image_position);\n"
    "    pixel_color = vec4(surface.rgb * color * light + shine, surface.a);\n"
    "}\n";

bool stk_sun_start(StkSunDrawing *drawing, StkError *error)
{
    *drawing = (StkSunDrawing){ 0 };

    if (!stk_shader_create(&drawing->shader, vertex_shader_source, fragment_shader_source, error)) {
        return false;
    }
    drawing->object_to_world_location = stk_shader_find_value(&drawing->shader, "object_to_world");
    drawing->world_to_window_location = stk_shader_find_value(&drawing->shader, "world_to_window");
    drawing->direction_location = stk_shader_find_value(&drawing->shader, "sun_direction");
    drawing->sun_color_location = stk_shader_find_value(&drawing->shader, "sun_color");
    drawing->sky_color_location = stk_shader_find_value(&drawing->shader, "sky_color");
    drawing->camera_position_location = stk_shader_find_value(&drawing->shader, "camera_position");
    drawing->color_location = stk_shader_find_value(&drawing->shader, "color");
    drawing->shine_color_location = stk_shader_find_value(&drawing->shader, "shine_color");
    drawing->sharpness_location = stk_shader_find_value(&drawing->shader, "sharpness");

    const unsigned char white_pixel[4] = { 255, 255, 255, 255 };
    stk_texture_create(&drawing->white, white_pixel, 1, 1, NULL); /* One pixel always fits. */
    return true;
}

void stk_sun_stop(StkSunDrawing *drawing)
{
    stk_texture_delete(&drawing->white);
    stk_shader_delete(&drawing->shader);
}

StkMesh stk_sun_create_mesh(const StkSunVertex *vertices, int vertex_count)
{
    /* The locations match the vertex shader above. */
    const StkVertexField fields[] = {
        { .location = 0, .number_count = 3, .offset = offsetof(StkSunVertex, position) },
        { .location = 1, .number_count = 3, .offset = offsetof(StkSunVertex, normal) },
        { .location = 2, .number_count = 2, .offset = offsetof(StkSunVertex, u) },
    };
    const StkVertexLayout layout = { fields, sizeof fields / sizeof fields[0], sizeof(StkSunVertex) };

    return stk_mesh_create(STK_MESH_TRIANGLES, vertices, vertex_count, &layout);
}

static void set_vector(const StkSunDrawing *drawing, int location, StkVec3 vector)
{
    const float numbers[3] = { vector.x, vector.y, vector.z };
    stk_shader_set_numbers(&drawing->shader, location, numbers, 3);
}

void stk_sun_set(const StkSunDrawing *drawing, StkSun sun)
{
    /* The shader needs length 1. */
    set_vector(drawing, drawing->direction_location,
               stk_vec3_multiply(sun.direction, 1.0f / stk_vec3_length(sun.direction)));
    set_vector(drawing, drawing->sun_color_location, sun.sun_color);
    set_vector(drawing, drawing->sky_color_location, sun.sky_color);
}

void stk_sun_set_camera(const StkSunDrawing *drawing, StkVec3 position)
{
    set_vector(drawing, drawing->camera_position_location, position);
}

void stk_sun_draw(const StkSunDrawing *drawing, const StkMesh *mesh, const StkTexture *texture, StkSunMaterial material,
                  StkMat4 object_to_world, StkMat4 world_to_window)
{
    float sharpness = fmaxf(material.sharpness, 1.0f);
    set_vector(drawing, drawing->color_location, material.color);
    set_vector(drawing, drawing->shine_color_location, material.shine_color);
    stk_shader_set_numbers(&drawing->shader, drawing->sharpness_location, &sharpness, 1);
    stk_shader_set_matrix(&drawing->shader, drawing->object_to_world_location, object_to_world.m);
    stk_shader_set_matrix(&drawing->shader, drawing->world_to_window_location, world_to_window.m);
    stk_graphics_draw(&drawing->shader, mesh, texture != NULL ? texture : &drawing->white);
}
