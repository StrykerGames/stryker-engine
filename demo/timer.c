#include "timer.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

double timer_seconds(void)
{
    LARGE_INTEGER ticks;
    LARGE_INTEGER ticks_per_second;

    QueryPerformanceCounter(&ticks);
    QueryPerformanceFrequency(&ticks_per_second);
    return (double)ticks.QuadPart / (double)ticks_per_second.QuadPart;
}

void timer_sleep_ms(unsigned int milliseconds)
{
    Sleep(milliseconds);
}
