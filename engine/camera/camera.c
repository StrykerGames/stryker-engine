#include "stk_camera.h"

StkCamera stk_camera_blend(StkCamera from, StkCamera to, float amount)
{
    return (StkCamera){
        .position = stk_vec3_blend(from.position, to.position, amount),
        .yaw = stk_blend(from.yaw, to.yaw, amount),
        .pitch = stk_blend(from.pitch, to.pitch, amount),
    };
}

StkMat4 stk_camera_view(StkCamera camera)
{
    StkVec3 to_centre = { -camera.position.x, -camera.position.y, -camera.position.z };
    StkMat4 view = stk_mat4_translation(to_centre);

    view = stk_mat4_multiply(stk_mat4_rotation_y(-camera.yaw), view);
    return stk_mat4_multiply(stk_mat4_rotation_x(-camera.pitch), view);
}
