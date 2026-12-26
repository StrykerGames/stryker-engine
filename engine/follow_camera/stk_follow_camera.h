#ifndef STK_FOLLOW_CAMERA_H
#define STK_FOLLOW_CAMERA_H

#include "stk_camera.h"
#include "stk_math3d.h"

typedef struct StkFollowCameraSettings {
    float distance_feet;           /* Behind the middle of the target. */
    float height_feet;             /* Above the target's position. */
    float look_down_degrees;
    float close_height_feet;       /* The same two when pulled in all the way, right above the target. */
    float close_look_down_degrees;
    float return_seconds;          /* How gently it moves back out once there is room. 0 is at once. */
    float swing_seconds;           /* How far the view trails behind in turns. 0 keeps it fixed to the target. */
    float view_degrees;            /* How much is seen from top to bottom when stopped. */
    float fast_view_degrees;       /* The same at fast_mph and above. Wider feels faster. */
    float fast_mph;                /* Above 0. */
} StkFollowCameraSettings;

typedef struct StkFollowCamera {
    float heading;    /* In radians. Set it to the target's heading to jump straight behind the target. */
    float pulled_in;  /* 0 at the full distance, 1 right above the target. */
    StkCamera camera; /* Worked out by stk_follow_camera_update. */
    float view_angle; /* In radians, for stk_mat4_perspective. Worked out by stk_follow_camera_update. */
} StkFollowCamera;

/* Call once per fixed update, after moving the target. heading is in radians, as for stk_mat4_rotation_y, and must not
   jump when passing a full turn. speed is in metres per second, forwards or backwards. */
void stk_follow_camera_update(StkFollowCamera *follow, const StkFollowCameraSettings *settings,
                              StkVec3 position, float heading, float speed, float seconds);

/* The rest is optional, for keeping things such as walls from blocking the view. This part does not know about them:
   the caller checks the line from the target to the farthest camera position, and says how much of it is clear. */

/* Where the camera would be if nothing were in the way. Call after stk_follow_camera_update. */
StkVec3 stk_follow_camera_farthest(const StkFollowCamera *follow, const StkFollowCameraSettings *settings,
                                   StkVec3 position);

/* clear_part is 1 if nothing is in the way, or for example 0.4 if only the nearest 0.4 of the distance is clear.
   Moves in at once and back out gently. Call once per fixed update, after stk_follow_camera_update. */
void stk_follow_camera_keep_clear(StkFollowCamera *follow, const StkFollowCameraSettings *settings,
                                  StkVec3 position, float clear_part, float seconds);

#endif
