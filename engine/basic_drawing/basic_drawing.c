#include "stk_basic_drawing.h"

#include <stddef.h>
#include "stk_units.h"

/* Runs once per corner: decides where it goes, and passes its texture position and colour on. */
static const char *vertex_shader_source =
    "#version 330 core\n"
    "layout(location = 0) in vec3 position;\n"
    "layout(location = 1) in vec3 color;\n"
    "layout(location = 2) in vec2 texture_position;\n"
    "uniform mat4 transform;\n"
    "uniform vec3 tint;\n"
    "out vec3 vertex_color;\n"
    "out vec2 image_position;\n"
    "void main()\n"
    "{\n"
    "    gl_Position = transform * vec4(position, 1.0);\n"
    "    vertex_color = color * tint;\n"
    "    image_position = texture_position;\n"
    "}\n";

/* Runs once per pixel: looks up the image colour and multiplies it by the corner colours, blended. */
static const char *fragment_shader_source =
    "#version 330 core\n"
    "in vec3 vertex_color;\n"
    "in vec2 image_position;\n"
    "uniform sampler2D image;\n"
    "uniform vec3 fade_color;\n"
    "uniform float fade_start;\n"
    "uniform float fade_end;\n"
    "out vec4 pixel_color;\n"
    "void main()\n"
    "{\n"
    "    pixel_color = texture(image, image_position) * vec4(vertex_color, 1.0);\n"
    "\n"
    "    // gl_FragCoord.w is 1 / the distance in front of the camera.\n"
    "    float fade = clamp((1.0 / gl_FragCoord.w - fade_start) / (fade_end - fade_start), 0.0, 1.0);\n"
    "    if (fade >= 1.0) {\n"
    "        discard; // Leaves out the pixel, so that it does not cover anything behind it.\n"
    "    }\n"
    "    pixel_color.rgb = mix(pixel_color.rgb, fade_color, fade);\n"
    "}\n";

/* Fading from here on means not fading: it is beyond anything drawn. */
#define NO_FADE_METRES 1000000.0f

StkMesh stk_basic_create_mesh(StkMeshShape shape, const StkBasicVertex *vertices, int vertex_count)
{
    /* The locations match the vertex shader above. */
    const StkVertexField fields[] = {
        { .location = 0, .number_count = 3, .offset = offsetof(StkBasicVertex, x) },
        { .location = 1, .number_count = 3, .offset = offsetof(StkBasicVertex, red) },
        { .location = 2, .number_count = 2, .offset = offsetof(StkBasicVertex, u) },
    };
    const StkVertexLayout layout = { fields, sizeof fields / sizeof fields[0], sizeof(StkBasicVertex) };

    return stk_mesh_create(shape, vertices, vertex_count, &layout);
}

#define GRID_SPACING_FEET 10.0f
#define GRID_LINES_EACH_SIDE 50 /* 500 ft from the centre to each edge. */
#define GRID_LINES_PER_STRONG_LINE 10

/* Lines fade out between these distances from the camera. Farther away they would crowd into the same pixels and
   shimmer. */
#define GRID_FADE_START_FEET 50.0f
#define GRID_FADE_END_FEET 150.0f
#define GRID_STRONG_FADE_START_FEET 150.0f
#define GRID_STRONG_FADE_END_FEET 400.0f

/* Makes either the strong lines or the ones between them. They are apart because they fade at different distances. */
static StkMesh create_grid(bool strong)
{
    StkBasicVertex vertices[(2 * GRID_LINES_EACH_SIDE + 1) * 4];
    float edge = stk_feet_to_metres(GRID_SPACING_FEET * GRID_LINES_EACH_SIDE);
    float shade = strong ? 0.60f : 0.27f;
    float height = strong ? 0.0f : -0.02f; /* Slightly lower, so that the strong lines are on top where they cross. */
    int count = 0;

    for (int line = -GRID_LINES_EACH_SIDE; line <= GRID_LINES_EACH_SIDE; line++) {
        if ((line % GRID_LINES_PER_STRONG_LINE == 0) != strong) {
            continue;
        }
        float offset = stk_feet_to_metres(GRID_SPACING_FEET * (float)line);

        vertices[count++] = (StkBasicVertex){ offset, height, -edge, 0.0f, 0.0f, shade, shade, shade };
        vertices[count++] = (StkBasicVertex){ offset, height, edge, 0.0f, 0.0f, shade, shade, shade };
        vertices[count++] = (StkBasicVertex){ -edge, height, offset, 0.0f, 0.0f, shade, shade, shade };
        vertices[count++] = (StkBasicVertex){ edge, height, offset, 0.0f, 0.0f, shade, shade, shade };
    }
    return stk_basic_create_mesh(STK_MESH_LINES, vertices, count);
}

static StkMesh create_box_outline(void)
{
    StkBasicVertex vertices[24];
    int count = 0;

    /* Corners are numbered 0 to 7. Bits 1, 2 and 4 say whether x, y and z are on the high side.
       An edge joins two corners that differ in one bit. */
    for (int corner = 0; corner < 8; corner++) {
        for (int bit = 1; bit <= 4; bit *= 2) {
            if (corner & bit) {
                continue; /* Already drawn from its other end. */
            }
            const int ends[2] = { corner, corner | bit };
            for (int i = 0; i < 2; i++) {
                vertices[count++] = (StkBasicVertex){
                    .x = ends[i] & 1 ? 1.0f : -1.0f,
                    .y = ends[i] & 2 ? 1.0f : -1.0f,
                    .z = ends[i] & 4 ? 1.0f : -1.0f,
                    .red = 1.0f, .green = 1.0f, .blue = 1.0f,
                };
            }
        }
    }
    return stk_basic_create_mesh(STK_MESH_LINES, vertices, count);
}

/* Distances are in metres. */
static void set_fade(const StkBasicDrawing *basic, StkVec3 color, float start, float end)
{
    const float color_numbers[3] = { color.x, color.y, color.z };

    stk_shader_set_numbers(&basic->shader, basic->fade_color_location, color_numbers, 3);
    stk_shader_set_numbers(&basic->shader, basic->fade_start_location, &start, 1);
    stk_shader_set_numbers(&basic->shader, basic->fade_end_location, &end, 1);
}

bool stk_basic_start(StkBasicDrawing *basic, StkError *error)
{
    *basic = (StkBasicDrawing){ 0 };

    if (!stk_shader_create(&basic->shader, vertex_shader_source, fragment_shader_source, error)) {
        return false;
    }
    basic->transform_location = stk_shader_find_value(&basic->shader, "transform");
    basic->tint_location = stk_shader_find_value(&basic->shader, "tint");
    basic->fade_color_location = stk_shader_find_value(&basic->shader, "fade_color");
    basic->fade_start_location = stk_shader_find_value(&basic->shader, "fade_start");
    basic->fade_end_location = stk_shader_find_value(&basic->shader, "fade_end");

    const unsigned char white_pixel[4] = { 255, 255, 255, 255 };
    stk_texture_create(&basic->white, white_pixel, 1, 1, NULL); /* One pixel always fits. */
    basic->grid = create_grid(false);
    basic->strong_grid = create_grid(true);
    basic->box_outline = create_box_outline();
    set_fade(basic, (StkVec3){ 0.0f, 0.0f, 0.0f }, NO_FADE_METRES, NO_FADE_METRES * 2.0f);
    return true;
}

void stk_basic_stop(StkBasicDrawing *basic)
{
    stk_mesh_delete(&basic->grid);
    stk_mesh_delete(&basic->strong_grid);
    stk_mesh_delete(&basic->box_outline);
    stk_texture_delete(&basic->white);
    stk_shader_delete(&basic->shader);
}

static void draw_tinted(const StkBasicDrawing *basic, const StkMesh *mesh, const StkTexture *texture, StkVec3 tint,
                        StkMat4 transform)
{
    const float tint_numbers[3] = { tint.x, tint.y, tint.z };

    stk_shader_set_matrix(&basic->shader, basic->transform_location, transform.m);
    stk_shader_set_numbers(&basic->shader, basic->tint_location, tint_numbers, 3);
    stk_graphics_draw(&basic->shader, mesh, texture != NULL ? texture : &basic->white);
}

void stk_basic_draw(const StkBasicDrawing *basic, const StkMesh *mesh, const StkTexture *texture, StkMat4 transform)
{
    draw_tinted(basic, mesh, texture, (StkVec3){ 1.0f, 1.0f, 1.0f }, transform);
}

void stk_basic_draw_grid(const StkBasicDrawing *basic, StkVec3 background, StkMat4 transform)
{
    set_fade(basic, background, stk_feet_to_metres(GRID_FADE_START_FEET), stk_feet_to_metres(GRID_FADE_END_FEET));
    stk_basic_draw(basic, &basic->grid, NULL, transform);
    set_fade(basic, background, stk_feet_to_metres(GRID_STRONG_FADE_START_FEET),
             stk_feet_to_metres(GRID_STRONG_FADE_END_FEET));
    stk_basic_draw(basic, &basic->strong_grid, NULL, transform);
    set_fade(basic, background, NO_FADE_METRES, NO_FADE_METRES * 2.0f); /* Nothing else fades. */
}

void stk_basic_draw_box_outline(const StkBasicDrawing *basic, StkVec3 half_size, StkVec3 color, StkMat4 transform)
{
    draw_tinted(basic, &basic->box_outline, NULL, color, stk_mat4_multiply(transform, stk_mat4_scale(half_size)));
}
