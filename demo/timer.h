#ifndef TIMER_H
#define TIMER_H

/* Seconds from a steady high-resolution clock. Only differences between two calls mean anything. */
double timer_seconds(void);

/* Pause for at least roughly this long, so the loop does not use a whole CPU core. */
void timer_sleep_ms(unsigned int milliseconds);

#endif
