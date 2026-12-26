#ifndef STK_VEHICLE_H
#define STK_VEHICLE_H

#include <stdbool.h>
#include "stk_math3d.h"

/* How a car performs, in the units players know. "Mph per second" is the speed gained or lost each second. */
typedef struct StkVehicleSettings {
    float top_speed_mph;
    float acceleration_mph_per_second; /* At full throttle from a standstill. Fades to nothing at top speed. */
    float braking_mph_per_second;      /* At full brake, before air and rolling resistance add to it. */
    float rolling_mph_per_second;      /* Lost to the tyres whenever the car moves. */

    float reverse_mph;                         /* Top speed backwards. Above 0. */
    float reverse_acceleration_mph_per_second; /* At full brake from a standstill, once stopped. */

    float turn_radius_feet;            /* The tightest turn, at low speed. */
    float cornering_mph_per_second;    /* The most sideways grip, about 22 for each g. Widens fast turns. */
    float steering_seconds;            /* Time for the wheels to go from straight to fully turned. Above 0. */

    /* Drifting: braking while steering, fast enough, breaks the back loose. The stick then sets how far the car
       slides, for as long as the throttle or brake is held. Centring the stick or letting go straightens it. */
    float drift_start_mph;                /* The slowest speed a drift can start at. It ends at half of this. */
    float drift_angle_degrees;            /* Between the nose and the way the car travels, at full stick. Above 0. */
    float drift_swing_seconds;            /* How long the nose takes to swing. Lower is snappier. Above 0. */
    float drift_cornering_mph_per_second; /* Replaces cornering_mph_per_second at the full angle. */
    float drift_slowing_mph_per_second;   /* Speed lost to the sliding tyres at the full angle. */

    float wall_scrape; /* Speed lost along a wall, as a part of the speed into it. 0 is ice, 0.5 is rough. */
} StkVehicleSettings;

/* What the driver is doing. Throttle and brake run from 0 to 1, and can be used together. Once the car has stopped,
   the brake backs it up, and the throttle then slows it. */
typedef struct StkVehicleControls {
    float throttle;
    float brake;
    float steering; /* -1 is full left, 1 is full right. */
} StkVehicleControls;

typedef struct StkVehicle {
    StkVec3 position; /* In metres. */
    float heading;    /* Where the nose points. In radians, for stk_mat4_rotation_y. 0 faces negative z, and left turns
                         add to it. Not limited to one full turn, so two updates can be blended. */
    float speed;      /* In metres per second. Below 0 when backing up. */
    float steering;   /* How far the wheels have turned so far, -1 to 1. Follows the control. */
    float slide;      /* How far the nose points left of the way the car travels, in radians. The car travels along
                         heading - slide. 0 unless drifting or just after hitting a wall. */
    bool drifting;
} StkVehicle;

/* Call once per fixed update. */
void stk_vehicle_update(StkVehicle *vehicle, const StkVehicleSettings *settings, StkVehicleControls controls,
                        float seconds);

/* Call when the car overlaps something solid, after stk_vehicle_update. push_direction points out of the wall, with
   length 1, and depth is how far to move to get clear, in metres. The car stays on the ground, so any upward part
   is ignored. Returns the speed at which it hit, straight into the wall, in metres per second. */
float stk_vehicle_hit_wall(StkVehicle *vehicle, const StkVehicleSettings *settings, StkVec3 push_direction,
                           float depth);

#endif
