#ifndef STK_SPARKS_H
#define STK_SPARKS_H

/* A graphics plugin: sparks that fly out, fall, bounce on flat ground and cool from white-hot to orange.
   Each is drawn as a short streak that adds light to whatever is behind it. */

#include <stdbool.h>
#include "stk_graphics.h"
#include "stk_math3d.h"

#define STK_SPARKS_MAX 512 /* When all are in use, a new spark replaces the oldest. */

typedef struct StkSparkSettings {
    StkVec3 hot_color;    /* Red, green and blue of a new spark. */
    StkVec3 cool_color;   /* Just before it goes out. */
    float life_seconds;   /* Of the longest-lived sparks. The shortest last a third of this. Above 0. */
    float spread_mph;     /* Random speed added in every direction, so they fan out. */
    float width_feet;
    float streak_seconds; /* A streak is as long as the way the spark flew in this time. */
    float ground_feet;    /* Height of the ground they bounce on. */
} StkSparkSettings;

typedef struct StkSpark {
    StkVec3 position;
    StkVec3 velocity;
    float age;  /* In seconds. */
    float life; /* Goes out at this age. 0 for a spark that is not in use. */
} StkSpark;

typedef struct StkSparks {
    StkSpark sparks[STK_SPARKS_MAX];
    int next_spark;
    unsigned int random;

    StkShader shader;
    int camera_to_window_location;
    StkMesh mesh; /* Filled again for every draw. */
} StkSparks;

/* Call after stk_graphics_start, with the same lookup. Gives the reason and returns false if it fails, leaving nothing
   to stop. */
bool stk_sparks_start(StkSparks *sparks, StkOpenGLLookup find_function, StkError *error);
void stk_sparks_stop(StkSparks *sparks);

/* Adds sparks at random places on the line between two points, which may be the same point.
   velocity is in metres per second. */
void stk_sparks_add(StkSparks *sparks, const StkSparkSettings *settings, StkVec3 from, StkVec3 to, StkVec3 velocity,
                    int count);

/* Call once per fixed update. */
void stk_sparks_update(StkSparks *sparks, const StkSparkSettings *settings, float seconds);

/* Draw this after everything solid. seconds_ago draws them as they were slightly before the last update, to match
   objects blended between two updates. */
void stk_sparks_draw(const StkSparks *sparks, const StkSparkSettings *settings, StkMat4 world_to_camera,
                     StkMat4 camera_to_window, float seconds_ago);

#endif
