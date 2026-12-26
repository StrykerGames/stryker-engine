#ifndef STK_UNITS_H
#define STK_UNITS_H

/* The engine measures speed in metres per second; players read mph. */
float stk_mph_to_metres_per_second(float mph);
float stk_metres_per_second_to_mph(float metres_per_second);
float stk_metres_to_feet(float metres);
float stk_feet_to_metres(float feet);

#endif
