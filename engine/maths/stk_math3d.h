#ifndef STK_MATH3D_H
#define STK_MATH3D_H

/* World directions: x is right, y is up, and forward is negative z. Distances are in metres.
   Angles are in radians. Positive turns are anticlockwise when the axis points at you. */

typedef struct StkVec3 {
    float x, y, z;
} StkVec3;

StkVec3 stk_vec3_add(StkVec3 a, StkVec3 b);
StkVec3 stk_vec3_subtract(StkVec3 a, StkVec3 b);
StkVec3 stk_vec3_multiply(StkVec3 vector, float amount);
float stk_vec3_length(StkVec3 vector);
StkVec3 stk_vec3_blend(StkVec3 from, StkVec3 to, float amount);

/* For directions of length 1: 1 if they match, 0 at right angles, -1 if opposite. */
float stk_vec3_dot(StkVec3 a, StkVec3 b);

/* A direction at right angles to both. */
StkVec3 stk_vec3_cross(StkVec3 a, StkVec3 b);

/* A 4x4 matrix holds a move, turn or projection. Stored column by column, as OpenGL expects:
   the value at (row, column) is m[column * 4 + row]. */
typedef struct StkMat4 {
    float m[16];
} StkMat4;

float stk_degrees_to_radians(float degrees);

/* amount 0 gives from, 1 gives to, 0.5 gives the point halfway. */
float stk_blend(float from, float to, float amount);

/* Combines two steps into one. The second argument happens first. */
StkMat4 stk_mat4_multiply(StkMat4 last, StkMat4 first);

StkMat4 stk_mat4_translation(StkVec3 offset);
StkMat4 stk_mat4_scale(StkVec3 scale);
StkMat4 stk_mat4_rotation_x(float angle);
StkMat4 stk_mat4_rotation_y(float angle);

/* Makes distant things smaller. aspect is window width / height.
   Anything closer than near_distance or beyond far_distance is not drawn. */
StkMat4 stk_mat4_perspective(float vertical_view_angle, float aspect, float near_distance, float far_distance);

#endif
