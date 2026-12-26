#ifndef FLY_CAMERA_H
#define FLY_CAMERA_H

#include "stk_camera.h"
#include "stk_input.h"

/* Free flight for looking around, not a driving camera. Call once per fixed update.
   Left stick moves, right stick looks, A goes faster. The triggers are left free for driving. */
void camera_fly(StkCamera *camera, const StkInput *input, float seconds);

#endif
