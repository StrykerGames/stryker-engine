#ifndef STK_GRAPHICS_H
#define STK_GRAPHICS_H

/* The graphics core: meshes, shaders, textures and draw calls on OpenGL 3.3, and nothing else.
   Plugins are ordinary C code built on this header.

   Every id below is a normal OpenGL id, so a plugin may also make its own OpenGL calls with them. For anything
   the core does not offer, fill in a StkMesh, StkShader or StkTexture yourself, or draw without stk_graphics_draw. */

#include <stdbool.h>
#include <stddef.h>
#include "stk_error.h"

/* Finds an OpenGL function by name, or returns NULL. The window library provides one,
   for example SDL_GL_GetProcAddress. */
typedef void *(*StkOpenGLLookup)(const char *function_name);

/* Call once, with an OpenGL 3.3 context current, before anything else here.
   Gives the reason and returns false if it fails. There is nothing to stop afterwards. */
bool stk_graphics_start(StkOpenGLLookup find_function, StkError *error);

/* Sets the drawing area, in pixels, and clears it. */
void stk_graphics_begin_frame(int width, int height, float red, float green, float blue);

/* ---- Meshes: shapes in graphics card memory ---- */

/* One value inside a vertex, such as its position. */
typedef struct StkVertexField {
    int location;     /* Matches "layout(location = ...)" in the vertex shader. */
    int number_count; /* How many floats it has, 1 to 4. */
    size_t offset;    /* Where it starts inside the vertex, from offsetof. */
} StkVertexField;

/* Describes your own vertex struct, which must hold floats. */
typedef struct StkVertexLayout {
    const StkVertexField *fields;
    int field_count;
    size_t vertex_size; /* sizeof your vertex struct. */
} StkVertexLayout;

typedef enum StkMeshShape {
    STK_MESH_TRIANGLES, /* Three vertices each. */
    STK_MESH_LINES,     /* Two vertices each. */
} StkMeshShape;

typedef struct StkMesh {
    unsigned int vertex_buffer; /* OpenGL buffer. */
    unsigned int vertex_array;  /* OpenGL vertex array, which remembers the layout. */
    unsigned int shape_type;    /* OpenGL shape, such as GL_TRIANGLES. */
    int vertex_count;
} StkMesh;

/* Copies the vertices to the graphics card, so the array can be freed afterwards. */
StkMesh stk_mesh_create(StkMeshShape shape, const void *vertices, int vertex_count, const StkVertexLayout *layout);
void stk_mesh_delete(StkMesh *mesh);

/* ---- Textures: images in graphics card memory ---- */

typedef struct StkTexture {
    unsigned int id;
} StkTexture;

/* Copies an image to the graphics card, so the pixels can be freed afterwards.
   pixels holds red, green, blue and alpha bytes, with the top row first.
   Gives the reason and returns false if it fails, leaving nothing to delete. */
bool stk_texture_create(StkTexture *texture, const unsigned char *pixels, int width, int height, StkError *error);
void stk_texture_delete(StkTexture *texture);

/* ---- Shaders: small programs that run on the graphics card ---- */

typedef struct StkShader {
    unsigned int id; /* OpenGL program. */
} StkShader;

/* Builds a shader from OpenGL shading language text.
   Gives the reason and returns false if it fails, leaving nothing to delete. */
bool stk_shader_create(StkShader *shader, const char *vertex_source, const char *fragment_source, StkError *error);
void stk_shader_delete(StkShader *shader);

/* Finds a "uniform" value by name. Do this once, not every frame. Returns -1 if the shader does not use it;
   setting location -1 does nothing. */
int stk_shader_find_value(const StkShader *shader, const char *name);

/* Values stay set until changed. number_count is 1 to 4; for anything else, returns false and sets nothing. */
bool stk_shader_set_numbers(const StkShader *shader, int location, const float *numbers,
                            int number_count);
void stk_shader_set_matrix(const StkShader *shader, int location, const float matrix[16]); /* Column by column. */

/* ---- Drawing ---- */

/* Draws a solid mesh, hidden by anything nearer. texture may be NULL if the shader does not use one;
   it goes in texture slot 0, and the other slots are left alone for plugins to use.

   Sets these OpenGL settings itself, so whatever a plugin did to them earlier cannot upset it: depth testing and
   writing, colour writing, blending, face culling, scissor and stencil tests, fill mode, texture slot 0, program and
   vertex array. A plugin that changes anything else, such as the framebuffer or drawing area, must put it back. */
void stk_graphics_draw(const StkShader *shader, const StkMesh *mesh, const StkTexture *texture);

#endif
