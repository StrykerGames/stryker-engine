#ifndef STK_COLLISION_H
#define STK_COLLISION_H

#include <stdbool.h>
#include "stk_math3d.h"

/* A solid box that can be moved and turned. */
typedef struct StkBox {
    StkMat4 to_world;  /* Where the middle is and which way it is turned. Moves and turns only, no scaling. */
    StkVec3 half_size; /* From the middle to each side, in metres. */
} StkBox;

/* The shortest move that separates two touching boxes: push box b this way, by this many metres. */
typedef struct StkContact {
    StkVec3 direction; /* Length 1, pointing from box a towards box b. */
    float depth;       /* 0 when the boxes only just touch. */
} StkContact;

/* True if the boxes overlap or just touch, and then fills in contact. */
bool stk_boxes_touch(const StkBox *a, const StkBox *b, StkContact *contact);

/* True if the straight line between two points meets the box, grown by margin metres on every side.
   part then says how far along it does: 0 at from, 1 at to. It is 0 if from is already inside. */
bool stk_box_meets_line(const StkBox *box, float margin, StkVec3 from, StkVec3 to, float *part);

#endif
