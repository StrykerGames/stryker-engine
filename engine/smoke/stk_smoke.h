#ifndef STK_SMOKE_H
#define STK_SMOKE_H

/* A graphics plugin: soft puffs of smoke that grow, drift and fade.
   The graphics core only draws solid meshes, so this also shows how a plugin can draw something see-through: it uses
   the core for its mesh and shader, and makes its own OpenGL calls for the rest. */

#include <stdbool.h>
#include "stk_graphics.h"
#include "stk_math3d.h"

#define STK_SMOKE_MAX_PUFFS 256 /* When all are in use, a new puff replaces the oldest. */

typedef struct StkSmokeSettings {
    StkVec3 color;        /* Red, green and blue. One colour for all, so the puffs need no sorting by distance. */
    float opacity;        /* Of one fresh puff, 0 to 1. Overlapping puffs look thicker. */
    float life_seconds;   /* Above 0. */
    float start_size_feet; /* From the middle to the edge. */
    float end_size_feet;
    float rise_mph;
} StkSmokeSettings;

typedef struct StkSmokePuff {
    StkVec3 position;
    StkVec3 velocity;
    float age;     /* In seconds. */
    float amount;  /* 0 for a puff that is not in use. */
    float variety; /* 0 to 1, so that no two look the same. */
} StkSmokePuff;

typedef struct StkSmoke {
    StkSmokePuff puffs[STK_SMOKE_MAX_PUFFS];
    int next_puff;
    unsigned int random;

    StkShader shader;
    int camera_to_window_location;
    int color_location;
    StkMesh mesh; /* Filled again for every draw. */
} StkSmoke;

/* Call after stk_graphics_start, with the same lookup. Gives the reason and returns false if it fails, leaving nothing
   to stop. */
bool stk_smoke_start(StkSmoke *smoke, StkOpenGLLookup find_function, StkError *error);
void stk_smoke_stop(StkSmoke *smoke);

/* Adds one puff. velocity is in metres per second. amount runs from 0 to 1, and thins the puff. */
void stk_smoke_add(StkSmoke *smoke, StkVec3 position, StkVec3 velocity, float amount);

/* Call once per fixed update. */
void stk_smoke_update(StkSmoke *smoke, const StkSmokeSettings *settings, float seconds);

/* Draw this after everything solid. */
void stk_smoke_draw(const StkSmoke *smoke, const StkSmokeSettings *settings, StkMat4 world_to_camera,
                    StkMat4 camera_to_window);

#endif
