#include "stk_vehicle.h"

#include <math.h>
#include "stk_units.h"

/* How firmly the driver must brake and steer to start a drift, each from 0 to 1. */
#define DRIFT_START_BRAKE 0.25f
#define DRIFT_START_STEERING 0.4f

/* A drift ends once the slide is smaller than this. */
#define DRIFT_END_DEGREES 3.0f

/* However hard the hit, at least this part of the speed along the wall is kept. Without it a car that hits nearly
   head-on would stick to the wall. */
#define WALL_KEEP_LEAST 0.25f

/* Works for one direction at a time: speed is how fast the car moves that way, go drives it that way, and stop is
   the pedal against it. */
static float change_speed(float speed, float top_speed_mph, float acceleration_mph_per_second, float go, float stop,
                          const StkVehicleSettings *settings, float part_of_drift, float seconds)
{
    float acceleration = stk_mph_to_metres_per_second(acceleration_mph_per_second);
    float braking = stk_mph_to_metres_per_second(settings->braking_mph_per_second);
    float rolling = stk_mph_to_metres_per_second(settings->rolling_mph_per_second);
    float sliding = stk_mph_to_metres_per_second(settings->drift_slowing_mph_per_second) * part_of_drift;

    /* Air resistance grows with the square of speed. Sized so that it cancels the engine at top speed. */
    float part_of_top_speed = speed / stk_mph_to_metres_per_second(top_speed_mph);
    float air = acceleration * part_of_top_speed * part_of_top_speed;

    /* The engine also overcomes the rolling loss, so the settings give the acceleration actually seen. */
    float engine = acceleration + rolling;
    float change = engine * go - braking * stop - rolling - air - sliding;

    /* Stop at 0, so the car always comes to rest before it changes direction. */
    return fmaxf(speed + change * seconds, 0.0f);
}

static float update_speed(float speed, const StkVehicleSettings *settings, StkVehicleControls controls,
                          float part_of_drift, float seconds)
{
    bool backwards = speed < 0.0f || (speed == 0.0f && controls.brake > controls.throttle);
    if (backwards) {
        return 0.0f - change_speed(-speed, settings->reverse_mph, settings->reverse_acceleration_mph_per_second,
                                   controls.brake, controls.throttle, settings, part_of_drift, seconds);
    }
    return change_speed(speed, settings->top_speed_mph, settings->acceleration_mph_per_second,
                        controls.throttle, controls.brake, settings, part_of_drift, seconds);
}

/* The fastest the car can turn at this speed, in radians per second. */
static float max_turn_rate(float speed, float turn_radius_feet, float cornering_mph_per_second)
{
    float slow_limit = speed / stk_feet_to_metres(turn_radius_feet);
    float grip = stk_mph_to_metres_per_second(cornering_mph_per_second);

    /* Turning pushes the car sideways by speed x turn rate, which the tyres must hold.
       Written without dividing first, so a stopped car is safe. */
    return slow_limit * speed <= grip ? slow_limit : grip / speed;
}

/* Starts and ends drifts, and returns the slide the driver is asking for, in radians. */
static float update_drifting(StkVehicle *vehicle, const StkVehicleSettings *settings, StkVehicleControls controls)
{
    float start_speed = stk_mph_to_metres_per_second(settings->drift_start_mph);

    if (!vehicle->drifting) {
        vehicle->drifting = vehicle->speed >= start_speed && controls.brake >= DRIFT_START_BRAKE
                            && fabsf(vehicle->steering) >= DRIFT_START_STEERING;
    }

    /* Steering right points the nose right of the way the car travels, which is a negative slide. */
    float power = fmaxf(controls.throttle, controls.brake);
    float wanted_slide = -vehicle->steering * power * stk_degrees_to_radians(settings->drift_angle_degrees);

    /* Both must be small, so that swinging from one side to the other does not end the drift. */
    float straight = stk_degrees_to_radians(DRIFT_END_DEGREES);
    bool straightened = fabsf(vehicle->slide) < straight && fabsf(wanted_slide) < straight;
    if (vehicle->drifting && (vehicle->speed < start_speed * 0.5f
                              || (straightened && controls.brake < DRIFT_START_BRAKE))) {
        vehicle->drifting = false;
    }
    return vehicle->drifting ? wanted_slide : 0.0f;
}

void stk_vehicle_update(StkVehicle *vehicle, const StkVehicleSettings *settings, StkVehicleControls controls,
                        float seconds)
{
    if (vehicle->speed == 0.0f) {
        /* A stopped car keeps pointing where it is, and sets off along its nose. */
        vehicle->slide = 0.0f;
    }

    float steering_step = seconds / settings->steering_seconds;
    float steering_left = controls.steering - vehicle->steering;
    vehicle->steering += fmaxf(-steering_step, fminf(steering_left, steering_step));

    /* Swing the nose towards the wanted slide: quick when far away, gentle when nearly there. */
    float travel_direction = vehicle->heading - vehicle->slide;
    float wanted_slide = update_drifting(vehicle, settings, controls);
    if (wanted_slide != vehicle->slide) {
        vehicle->slide = stk_blend(vehicle->slide, wanted_slide, 1.0f - expf(-seconds / settings->drift_swing_seconds));
    }
    /* A wall can leave the nose further round than any drift, so stop at 1. */
    float part_of_drift = fminf(fabsf(vehicle->slide) / stk_degrees_to_radians(settings->drift_angle_degrees), 1.0f);

    float new_speed = update_speed(vehicle->speed, settings, controls, part_of_drift, seconds);

    /* The average of the old and new speed gives the distance covered while the speed changes. */
    float average_speed = (vehicle->speed + new_speed) * 0.5f;
    vehicle->speed = new_speed;

    /* Full steering is always the tightest turn the speed allows, so the whole stick range stays useful.
       Steering right lowers the heading, or raises it when backing up. */
    float turning_speed = fabsf(average_speed);
    float forwards_or_back = average_speed < 0.0f ? -1.0f : 1.0f;
    float grip_turn = -vehicle->steering * forwards_or_back
                      * max_turn_rate(turning_speed, settings->turn_radius_feet, settings->cornering_mph_per_second);

    /* A sliding car is pulled the way its nose points. Blending by angle avoids a jolt as a drift starts or ends. */
    float drift_turn = copysignf(max_turn_rate(turning_speed, settings->turn_radius_feet,
                                               settings->drift_cornering_mph_per_second), vehicle->slide);
    float turn = stk_blend(grip_turn, drift_turn, part_of_drift) * seconds;

    /* Moving along the direction halfway through the turn keeps a circle a circle. */
    float direction = travel_direction + turn * 0.5f;
    vehicle->position.x -= sinf(direction) * average_speed * seconds;
    vehicle->position.z -= cosf(direction) * average_speed * seconds;

    vehicle->heading = travel_direction + turn + vehicle->slide;
}

float stk_vehicle_hit_wall(StkVehicle *vehicle, const StkVehicleSettings *settings, StkVec3 push_direction, float depth)
{
    vehicle->position.x += push_direction.x * depth;
    vehicle->position.z += push_direction.z * depth;

    /* The way the car travels, and the direction to its left. Backing up, it really moves the opposite way. */
    float travel_direction = vehicle->heading - vehicle->slide;
    StkVec3 travel = { -sinf(travel_direction), 0.0f, -cosf(travel_direction) };
    StkVec3 left = { travel.z, 0.0f, -travel.x };

    /* Split the travel into a part into the wall, which the wall stops, and a part along it. */
    push_direction.y = 0.0f;
    float into_wall = stk_vec3_dot(travel, push_direction) * (vehicle->speed < 0.0f ? 1.0f : -1.0f);
    if (into_wall <= 0.0f) {
        return 0.0f; /* Already moving away. */
    }
    StkVec3 along_wall =
        stk_vec3_subtract(travel, stk_vec3_multiply(push_direction, stk_vec3_dot(travel, push_direction)));
    float part_along = stk_vec3_length(along_wall);
    float part_kept = fmaxf(part_along - settings->wall_scrape * into_wall, part_along * WALL_KEEP_LEAST);
    float hit_speed = fabsf(vehicle->speed) * into_wall;
    vehicle->speed *= part_kept;

    if (part_along > 0.0f) {
        /* Travel along the wall at once. The nose stays where it is, and stk_vehicle_update swings it round. */
        vehicle->slide -= atan2f(stk_vec3_dot(along_wall, left), stk_vec3_dot(along_wall, travel));
    }
    return hit_speed;
}
