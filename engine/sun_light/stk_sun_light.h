#ifndef STK_SUN_LIGHT_H
#define STK_SUN_LIGHT_H

/* A graphics plugin: textured meshes lit by a sun, which shines the same way everywhere.
   Built only on the public graphics core. Surfaces can shine. There are no shadows. */

#include <stdbool.h>
#include "stk_graphics.h"
#include "stk_math3d.h"

typedef struct StkSunVertex {
    StkVec3 position;
    StkVec3 normal; /* The way the surface faces, with length 1. */
    float u, v;     /* Position on the texture image: 0 to 1, from the bottom left. */
} StkSunVertex;

/* Colours are red, green and blue in x, y and z. A surface facing the sun shows its texture unchanged
   when sun_color and sky_color add up to 1. */
typedef struct StkSun {
    StkVec3 direction; /* From the ground towards the sun, in the world. Any length except 0. */
    StkVec3 sun_color; /* Added where a surface faces the sun, fading to nothing as it turns side-on. */
    StkVec3 sky_color; /* Reaches every surface, so the far side is not black. */
} StkSun;

/* How a surface looks. A shine_color of 0 is completely dull. */
typedef struct StkSunMaterial {
    StkVec3 color;       /* Red, green and blue, multiplied with the texture. White leaves it unchanged. */
    StkVec3 shine_color; /* Added on top of the texture where the sun reflects towards the camera. */
    float sharpness;     /* Low gives a wide, soft highlight. High gives a small, crisp one. Below 1 counts as 1. */
} StkSunMaterial;

typedef struct StkSunDrawing {
    StkShader shader;
    int object_to_world_location;
    int world_to_window_location;
    int direction_location;
    int sun_color_location;
    int sky_color_location;
    int camera_position_location;
    int color_location;
    int shine_color_location;
    int sharpness_location;
    StkTexture white; /* One white pixel, for meshes without an image. */
} StkSunDrawing;

/* Call after stk_graphics_start. Gives the reason and returns false if it fails, leaving nothing to stop. */
bool stk_sun_start(StkSunDrawing *drawing, StkError *error);
void stk_sun_stop(StkSunDrawing *drawing);

/* Makes a mesh of triangles. Pass the result to stk_mesh_delete when finished with it. */
StkMesh stk_sun_create_mesh(const StkSunVertex *vertices, int vertex_count);

/* Used by every stk_sun_draw until changed. Set it once before the first draw. */
void stk_sun_set(const StkSunDrawing *drawing, StkSun sun);

/* Where the camera is, in the world. Shine depends on it. Set it every frame before drawing. */
void stk_sun_set_camera(const StkSunDrawing *drawing, StkVec3 position);

/* texture may be NULL. object_to_world may move, turn and resize the mesh, but stretching it more in one
   direction than another gives wrong lighting. */
void stk_sun_draw(const StkSunDrawing *drawing, const StkMesh *mesh, const StkTexture *texture, StkSunMaterial material,
                  StkMat4 object_to_world, StkMat4 world_to_window);

#endif
