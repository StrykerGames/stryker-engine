#include "stk_math3d.h"

#include <math.h>

float stk_degrees_to_radians(float degrees)
{
    return degrees * (3.14159265f / 180.0f);
}

float stk_blend(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

StkVec3 stk_vec3_add(StkVec3 a, StkVec3 b)
{
    return (StkVec3){ a.x + b.x, a.y + b.y, a.z + b.z };
}

StkVec3 stk_vec3_subtract(StkVec3 a, StkVec3 b)
{
    return (StkVec3){ a.x - b.x, a.y - b.y, a.z - b.z };
}

StkVec3 stk_vec3_multiply(StkVec3 vector, float amount)
{
    return (StkVec3){ vector.x * amount, vector.y * amount, vector.z * amount };
}

float stk_vec3_length(StkVec3 vector)
{
    return sqrtf(stk_vec3_dot(vector, vector));
}

StkVec3 stk_vec3_blend(StkVec3 from, StkVec3 to, float amount)
{
    return (StkVec3){ stk_blend(from.x, to.x, amount), stk_blend(from.y, to.y, amount),
                      stk_blend(from.z, to.z, amount) };
}

float stk_vec3_dot(StkVec3 a, StkVec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

StkVec3 stk_vec3_cross(StkVec3 a, StkVec3 b)
{
    return (StkVec3){
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
    };
}

StkMat4 stk_mat4_multiply(StkMat4 last, StkMat4 first)
{
    StkMat4 result;

    for (int column = 0; column < 4; column++) {
        for (int row = 0; row < 4; row++) {
            float sum = 0.0f;
            for (int i = 0; i < 4; i++) {
                sum += last.m[i * 4 + row] * first.m[column * 4 + i];
            }
            result.m[column * 4 + row] = sum;
        }
    }
    return result;
}

/* In the matrices below, each written line is one column. */

StkMat4 stk_mat4_translation(StkVec3 offset)
{
    return (StkMat4){ {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        offset.x, offset.y, offset.z, 1.0f,
    } };
}

StkMat4 stk_mat4_scale(StkVec3 scale)
{
    return (StkMat4){ {
        scale.x, 0.0f, 0.0f, 0.0f,
        0.0f, scale.y, 0.0f, 0.0f,
        0.0f, 0.0f, scale.z, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    } };
}

StkMat4 stk_mat4_rotation_x(float angle)
{
    float c = cosf(angle);
    float s = sinf(angle);

    return (StkMat4){ {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f,    c,    s, 0.0f,
        0.0f,   -s,    c, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    } };
}

StkMat4 stk_mat4_rotation_y(float angle)
{
    float c = cosf(angle);
    float s = sinf(angle);

    return (StkMat4){ {
           c, 0.0f,   -s, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
           s, 0.0f,    c, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    } };
}

StkMat4 stk_mat4_perspective(float vertical_view_angle, float aspect, float near_distance, float far_distance)
{
    float scale = 1.0f / tanf(vertical_view_angle / 2.0f);
    float depth = near_distance - far_distance;

    return (StkMat4){ {
        scale / aspect, 0.0f, 0.0f, 0.0f,
        0.0f, scale, 0.0f, 0.0f,
        0.0f, 0.0f, (far_distance + near_distance) / depth, -1.0f,
        0.0f, 0.0f, 2.0f * far_distance * near_distance / depth, 0.0f,
    } };
}
