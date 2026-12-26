#ifndef STK_MODEL_H
#define STK_MODEL_H

#include <stdbool.h>
#include "stk_error.h"
#include "stk_math3d.h"

/* What the file says about one corner of a triangle. Nothing here depends on how it will be drawn. */
typedef struct StkModelVertex {
    StkVec3 position;
    StkVec3 normal; /* The way the surface faces, with length 1. Worked out from the triangle if the file has none. */
    float u, v;     /* Position on the texture image: 0 to 1, from the bottom left. 0 if the file has none. */
} StkModelVertex;

#define STK_MODEL_NAME_LENGTH 64

/* How a surface looks, apart from its texture. */
typedef struct StkModelMaterial {
    char name[STK_MODEL_NAME_LENGTH];
    StkVec3 color;         /* Red, green and blue, multiplied with the texture. White if the file is silent. */
    StkVec3 shine_color;   /* Of the highlight. 0 is dull, which is also used if the file is silent. */
    float shine_sharpness; /* Low gives a wide, soft highlight. High gives a small, crisp one. */
} StkModelMaterial;

/* A named piece of the model, such as one wheel. */
typedef struct StkModelObject {
    char name[STK_MODEL_NAME_LENGTH]; /* A longer name in the file is cut short. */
} StkModelObject;

/* A run of triangles that share an object and a material. */
typedef struct StkModelPart {
    int object;   /* Index into objects, or -1 if the file names none. */
    int material; /* Index into materials, or -1 if the file names none. */
    int first_vertex;
    int vertex_count;
} StkModelPart;

/* A model in normal memory. All its arrays are owned here and freed by stk_model_free. */
typedef struct StkModel {
    StkModelVertex *vertices; /* Three per triangle. */
    int vertex_count;
    StkModelPart *parts; /* Together they cover every vertex, in order. One object or material can have several. */
    int part_count;
    StkModelMaterial *materials;
    int material_count;
    StkModelObject *objects;
    int object_count;
} StkModel;

/* Reads the shape, surface directions, texture positions, names and materials from an OBJ text file:
   1 unit is 1 metre, y is up, forward is negative z.
   Materials come from the MTL file it names, in the same folder: Kd is the colour, Ks the shine colour and Ns its
   sharpness. The numbers are kept as they are; Blender writes Kd as amounts of light, not screen colours. Everything
   else in that file is skipped. If the MTL file is missing, the materials are left white and
   dull and error says so, but the model still loads and this returns true.
   Gives the reason and returns false if it fails, leaving nothing to free. */
bool stk_model_load_obj(StkModel *model, const char *path, StkError *error);

/* The smallest upright box that holds the whole model, in its own space. */
void stk_model_bounds(const StkModel *model, StkVec3 *middle, StkVec3 *half_size);

void stk_model_free(StkModel *model);

#endif
