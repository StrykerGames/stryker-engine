#include "stk_units.h"

float stk_mph_to_metres_per_second(float mph)
{
    return mph * 0.44704f; /* exact: 1 mile = 1609.344 m, 1 hour = 3600 s */
}

float stk_metres_per_second_to_mph(float metres_per_second)
{
    return metres_per_second / 0.44704f;
}

float stk_metres_to_feet(float metres)
{
    return metres / 0.3048f; /* exact: 1 foot = 0.3048 m */
}

float stk_feet_to_metres(float feet)
{
    return feet * 0.3048f;
}
