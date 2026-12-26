#ifndef STK_INPUT_H
#define STK_INPUT_H

#include <stdbool.h>
#include <SDL_events.h>
#include <SDL_gamecontroller.h>

/* Sticks run from -1 to 1, with right and up positive. Triggers run from 0 to 1. */
typedef struct StkInput {
    float left_x;
    float left_y;
    float right_x;
    float right_y;
    float left_trigger;
    float right_trigger;
    bool buttons[SDL_CONTROLLER_BUTTON_MAX]; /* For example buttons[SDL_CONTROLLER_BUTTON_A]. */

    SDL_GameController *controller; /* Owned here. NULL when none is connected. */
} StkInput;

/* Start with StkInput input = { 0 }; */

/* Pass every SDL event here, so controllers can be plugged in and out at any time. */
void stk_input_handle_event(StkInput *input, const SDL_Event *event);

/* Read the current values. Call once per frame, after handling events. */
void stk_input_update(StkInput *input);

/* Release the controller. Call before SDL_Quit. */
void stk_input_close(StkInput *input);

#endif
