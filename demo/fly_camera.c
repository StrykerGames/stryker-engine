#include "fly_camera.h"

#include <math.h>
#include "stk_units.h"

#define FLY_MPH 20.0f
#define FAST_FLY_MPH 100.0f
#define LOOK_DEGREES_PER_SECOND 120.0f
#define MAX_PITCH_DEGREES 89.0f /* Stops the view tipping over backwards. */

void camera_fly(StkCamera *camera, const StkInput *input, float seconds)
{
    float look = stk_degrees_to_radians(LOOK_DEGREES_PER_SECOND) * seconds;
    float max_pitch = stk_degrees_to_radians(MAX_PITCH_DEGREES);

    camera->yaw -= input->right_x * look;
    camera->pitch += input->right_y * look;
    camera->pitch = fmaxf(-max_pitch, fminf(camera->pitch, max_pitch));

    float sideways = input->left_x;
    float forward = input->left_y;
    float amount = sqrtf(sideways * sideways + forward * forward);
    if (amount > 1.0f) {
        /* Keeps diagonal movement from going over full speed. */
        sideways /= amount;
        forward /= amount;
    }

    bool fast = input->buttons[SDL_CONTROLLER_BUTTON_A];
    float distance = stk_mph_to_metres_per_second(fast ? FAST_FLY_MPH : FLY_MPH) * seconds;
    StkVec3 forward_direction = {
        -sinf(camera->yaw) * cosf(camera->pitch),
        sinf(camera->pitch),
        -cosf(camera->yaw) * cosf(camera->pitch),
    };
    StkVec3 right_direction = { cosf(camera->yaw), 0.0f, -sinf(camera->yaw) };

    camera->position.x += (forward_direction.x * forward + right_direction.x * sideways) * distance;
    camera->position.y += (forward_direction.y * forward + right_direction.y * sideways) * distance;
    camera->position.z += (forward_direction.z * forward + right_direction.z * sideways) * distance;
}
