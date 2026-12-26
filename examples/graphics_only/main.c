/* Uses only the graphics core of Stryker Engine, and the error text it fills in, with its own window, loop, vertex
   format and shader. The window here comes from SDL2, but any library that makes an OpenGL 3.3 context will do. */

#include <stddef.h>
#include <stdio.h>

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "stk_graphics.h"

typedef struct FlatVertex {
    float x, y;
    float red, green, blue;
} FlatVertex;

static const FlatVertex triangle[] = {
    { -0.6f, -0.5f, 1.0f, 0.3f, 0.2f },
    {  0.6f, -0.5f, 0.2f, 0.9f, 0.4f },
    {  0.0f,  0.7f, 0.2f, 0.5f, 1.0f },
};

static const char *vertex_source =
    "#version 330 core\n"
    "layout(location = 0) in vec2 position;\n"
    "layout(location = 1) in vec3 color;\n"
    "uniform float angle;\n"
    "uniform float aspect;\n" /* Window width / height. */
    "out vec3 vertex_color;\n"
    "void main()\n"
    "{\n"
    "    float c = cos(angle);\n"
    "    float s = sin(angle);\n"
    "    vec2 turned = vec2(position.x * c - position.y * s, position.x * s + position.y * c);\n"
    "    gl_Position = vec4(turned.x / aspect, turned.y, 0.0, 1.0);\n"
    "    vertex_color = color;\n"
    "}\n";

static const char *fragment_source =
    "#version 330 core\n"
    "in vec3 vertex_color;\n"
    "out vec4 pixel_color;\n"
    "void main()\n"
    "{\n"
    "    pixel_color = vec4(vertex_color, 1.0);\n"
    "}\n";

/* Returns false if the drawing could not start. */
static bool run(SDL_Window *window)
{
    StkError error = { 0 };
    StkShader shader;
    if (!stk_graphics_start(SDL_GL_GetProcAddress, &error)
        || !stk_shader_create(&shader, vertex_source, fragment_source, &error)) {
        fprintf(stderr, "%s\n", error.text);
        return false;
    }
    int angle_location = stk_shader_find_value(&shader, "angle");
    int aspect_location = stk_shader_find_value(&shader, "aspect");

    const StkVertexField fields[] = {
        { .location = 0, .number_count = 2, .offset = offsetof(FlatVertex, x) },
        { .location = 1, .number_count = 3, .offset = offsetof(FlatVertex, red) },
    };
    const StkVertexLayout layout = { fields, 2, sizeof(FlatVertex) };
    StkMesh mesh = stk_mesh_create(STK_MESH_TRIANGLES, triangle, 3, &layout);

    SDL_GL_SetSwapInterval(1);
    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }

        int width;
        int height;
        SDL_GL_GetDrawableSize(window, &width, &height);
        float aspect = (float)width / (float)height;
        float angle = (float)SDL_GetTicks() / 1000.0f; /* One radian a second. */

        stk_graphics_begin_frame(width, height, 0.08f, 0.08f, 0.10f);
        stk_shader_set_numbers(&shader, angle_location, &angle, 1);
        stk_shader_set_numbers(&shader, aspect_location, &aspect, 1);
        stk_graphics_draw(&shader, &mesh, NULL);
        SDL_GL_SwapWindow(window);
    }

    stk_mesh_delete(&mesh);
    stk_shader_delete(&shader);
    return true;
}

int main(void)
{
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "Could not start SDL: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    SDL_Window *window = SDL_CreateWindow("Stryker Engine graphics core only", SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED, 800, 600, SDL_WINDOW_OPENGL);
    SDL_GLContext gl_context = window != NULL ? SDL_GL_CreateContext(window) : NULL;
    bool worked = false;
    if (gl_context != NULL) {
        worked = run(window);
        SDL_GL_DeleteContext(gl_context);
    } else {
        fprintf(stderr, "Could not open an OpenGL 3.3 window: %s\n", SDL_GetError());
    }

    if (window != NULL) {
        SDL_DestroyWindow(window);
    }
    SDL_Quit();
    return worked ? 0 : 1;
}
