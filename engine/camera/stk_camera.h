#ifndef STK_CAMERA_H
#define STK_CAMERA_H

#include "stk_math3d.h"

typedef struct StkCamera {
    StkVec3 position;
    float yaw;   /* Radians. 0 looks forward (negative z), positive turns left. */
    float pitch; /* Radians. 0 is level, positive looks up. */
} StkCamera;

/* amount 0 gives from, 1 gives to. */
StkCamera stk_camera_blend(StkCamera from, StkCamera to, float amount);

/* Moves the world so that the camera is at the centre, looking forward. */
StkMat4 stk_camera_view(StkCamera camera);

#endif
