#include "stk_collision.h"

#include <math.h>

/* The box's middle, and the directions of its three sides. These are the columns of its matrix. */
typedef struct BoxAxes {
    StkVec3 middle;
    StkVec3 directions[3];
    float half_sizes[3];
} BoxAxes;

static StkVec3 matrix_column(const StkMat4 *matrix, int column)
{
    const float *values = &matrix->m[column * 4];
    return (StkVec3){ values[0], values[1], values[2] };
}

static BoxAxes get_axes(const StkBox *box)
{
    return (BoxAxes){
        .middle = matrix_column(&box->to_world, 3),
        .directions = {
            matrix_column(&box->to_world, 0),
            matrix_column(&box->to_world, 1),
            matrix_column(&box->to_world, 2),
        },
        .half_sizes = { box->half_size.x, box->half_size.y, box->half_size.z },
    };
}

/* How far the box reaches from its middle along a direction. */
static float reach(const BoxAxes *box, StkVec3 direction)
{
    float total = 0.0f;
    for (int i = 0; i < 3; i++) {
        total += box->half_sizes[i] * fabsf(stk_vec3_dot(box->directions[i], direction));
    }
    return total;
}

/* Looks only along one direction, which must have length 1. Returns false if there is a gap between the boxes.
   Otherwise, keeps this direction in contact if it is the shortest way out so far. */
static bool check_direction(const BoxAxes *a, const BoxAxes *b, StkVec3 direction, StkContact *contact)
{
    float distance = stk_vec3_dot(stk_vec3_subtract(b->middle, a->middle), direction);
    if (distance < 0.0f) {
        /* Always point from a towards b. */
        direction = stk_vec3_multiply(direction, -1.0f);
        distance = -distance;
    }

    float depth = reach(a, direction) + reach(b, direction) - distance;
    if (depth < 0.0f) {
        return false;
    }
    if (depth < contact->depth) {
        contact->depth = depth;
        contact->direction = direction;
    }
    return true;
}

/* If two boxes are apart, there is a gap along at least one of 15 directions: the three side directions
   of each box, and the nine directions at right angles to one edge from each. No gap means they touch,
   and the direction with the least overlap is the shortest way to separate them.
   This is known as the separating axis test. */
bool stk_boxes_touch(const StkBox *box_a, const StkBox *box_b, StkContact *contact)
{
    BoxAxes a = get_axes(box_a);
    BoxAxes b = get_axes(box_b);
    StkContact shortest = { .depth = INFINITY };

    for (int i = 0; i < 3; i++) {
        if (!check_direction(&a, &b, a.directions[i], &shortest)
            || !check_direction(&a, &b, b.directions[i], &shortest)) {
            return false;
        }
    }

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            StkVec3 direction = stk_vec3_cross(a.directions[i], b.directions[j]);
            float length = stk_vec3_length(direction);
            if (length < 0.001f) {
                continue; /* Parallel edges give no direction, and the side directions already cover that case. */
            }
            if (!check_direction(&a, &b, stk_vec3_multiply(direction, 1.0f / length), &shortest)) {
                return false;
            }
        }
    }

    *contact = shortest;
    return true;
}

/* Each pair of opposite sides has a slab of space between them. The line is in the box where it is in all three. */
bool stk_box_meets_line(const StkBox *box, float margin, StkVec3 from, StkVec3 to, float *part)
{
    BoxAxes axes = get_axes(box);
    StkVec3 start = stk_vec3_subtract(from, axes.middle);
    StkVec3 line = stk_vec3_subtract(to, from);
    float enter = 0.0f;
    float leave = 1.0f;

    for (int i = 0; i < 3; i++) {
        float position = stk_vec3_dot(start, axes.directions[i]);
        float change = stk_vec3_dot(line, axes.directions[i]);
        float half_size = axes.half_sizes[i] + margin;

        if (fabsf(change) < 0.000001f) {
            if (fabsf(position) > half_size) {
                return false; /* Runs alongside this slab, outside it. */
            }
            continue;
        }
        float one_side = (-half_size - position) / change;
        float other_side = (half_size - position) / change;
        enter = fmaxf(enter, fminf(one_side, other_side));
        leave = fminf(leave, fmaxf(one_side, other_side));
        if (enter > leave) {
            return false;
        }
    }
    *part = enter;
    return true;
}
