#include "stk_follow_camera.h"

#include <math.h>
#include "stk_units.h"

/* Below this the camera counts as fully back, so that easing out comes to an end. */
#define PULLED_IN_LEAST 0.001f

/* Puts the camera behind the target, nearer and higher the more it is pulled in. */
static void place_camera(StkFollowCamera *follow, const StkFollowCameraSettings *settings, StkVec3 position)
{
    float pulled_in = follow->pulled_in;
    float distance = stk_feet_to_metres(settings->distance_feet) * (1.0f - pulled_in);
    StkVec3 offset = {
        sinf(follow->heading) * distance,
        stk_feet_to_metres(stk_blend(settings->height_feet, settings->close_height_feet, pulled_in)),
        cosf(follow->heading) * distance,
    };
    follow->camera = (StkCamera){
        .position = stk_vec3_add(position, offset),
        .yaw = follow->heading,
        .pitch = -stk_degrees_to_radians(
            stk_blend(settings->look_down_degrees, settings->close_look_down_degrees, pulled_in)),
    };
}

void stk_follow_camera_update(StkFollowCamera *follow, const StkFollowCameraSettings *settings,
                              StkVec3 position, float heading, float speed, float seconds)
{
    /* Close part of the gap each update: quick when far behind, gentle when nearly there. */
    float part_of_gap = 1.0f;
    if (settings->swing_seconds > 0.0f) {
        part_of_gap = 1.0f - expf(-seconds / settings->swing_seconds);
    }
    follow->heading = stk_blend(follow->heading, heading, part_of_gap);

    /* Only the heading trails, so the target never pulls away or gets hit. */
    place_camera(follow, settings, position);

    float part_of_fast = fminf(fabsf(speed) / stk_mph_to_metres_per_second(settings->fast_mph), 1.0f);
    follow->view_angle =
        stk_degrees_to_radians(stk_blend(settings->view_degrees, settings->fast_view_degrees, part_of_fast));
}

StkVec3 stk_follow_camera_farthest(const StkFollowCamera *follow, const StkFollowCameraSettings *settings,
                                   StkVec3 position)
{
    StkFollowCamera farthest = { .heading = follow->heading };
    place_camera(&farthest, settings, position);
    return farthest.camera.position;
}

void stk_follow_camera_keep_clear(StkFollowCamera *follow, const StkFollowCameraSettings *settings,
                                  StkVec3 position, float clear_part, float seconds)
{
    float needed = 1.0f - clear_part;

    if (settings->return_seconds > 0.0f) {
        follow->pulled_in *= expf(-seconds / settings->return_seconds);
    } else {
        follow->pulled_in = 0.0f;
    }
    if (follow->pulled_in < PULLED_IN_LEAST) {
        follow->pulled_in = 0.0f;
    }
    follow->pulled_in = fmaxf(follow->pulled_in, needed); /* At once, so that the view is never blocked. */
    place_camera(follow, settings, position);
}
