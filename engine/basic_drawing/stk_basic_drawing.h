#ifndef STK_BASIC_DRAWING_H
#define STK_BASIC_DRAWING_H

/* A graphics plugin: textured meshes, a ground grid and box outlines.
   Built only on the public graphics core, so it also shows how to write your own. */

#include <stdbool.h>
#include "stk_graphics.h"
#include "stk_math3d.h"

typedef struct StkBasicVertex {
    float x, y, z;
    float u, v; /* Position on the texture image: 0 to 1, from the bottom left. */
    float red, green, blue; /* Multiplied with the texture. White leaves it unchanged. */
} StkBasicVertex;

typedef struct StkBasicDrawing {
    StkShader shader;
    int transform_location;
    int tint_location; /* A colour for the whole mesh. */
    int fade_color_location;
    int fade_start_location;
    int fade_end_location;
    StkTexture white;    /* One white pixel, for meshes without an image. */
    StkMesh grid;        /* Ground at height 0: a line every 10 ft, except where the strong ones are. */
    StkMesh strong_grid; /* A brighter line every 100 ft. */
    StkMesh box_outline; /* The edges of a box reaching 1 metre from its middle. */
} StkBasicDrawing;

/* Call after stk_graphics_start. Gives the reason and returns false if it fails, leaving nothing to stop. */
bool stk_basic_start(StkBasicDrawing *basic, StkError *error);
void stk_basic_stop(StkBasicDrawing *basic);

/* Pass the result to stk_mesh_delete when finished with it. */
StkMesh stk_basic_create_mesh(StkMeshShape shape, const StkBasicVertex *vertices, int vertex_count);

/* In all of these, transform takes the mesh from its own space all the way to the window. */

/* texture may be NULL. */
void stk_basic_draw(const StkBasicDrawing *basic, const StkMesh *mesh, const StkTexture *texture, StkMat4 transform);

/* Lines fade into the background colour with distance, all of them by 400 ft, because crowded lines shimmer. */
void stk_basic_draw_grid(const StkBasicDrawing *basic, StkVec3 background, StkMat4 transform);

/* For checking collision shapes. transform takes the middle of the box to the window. */
void stk_basic_draw_box_outline(const StkBasicDrawing *basic, StkVec3 half_size, StkVec3 color, StkMat4 transform);

#endif
