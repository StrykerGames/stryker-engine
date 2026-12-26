#include "stk_input.h"

#include <math.h>
#include <SDL_keyboard.h>

/* Worn sticks and triggers rarely rest at exactly zero, so small values are ignored. */
#define STICK_DEAD_ZONE 0.15f
#define TRIGGER_DEAD_ZONE 0.05f

static void open_first_controller(StkInput *input)
{
    for (int i = 0; i < SDL_NumJoysticks() && input->controller == NULL; i++) {
        if (SDL_IsGameController(i)) {
            input->controller = SDL_GameControllerOpen(i);
        }
    }
}

void stk_input_handle_event(StkInput *input, const SDL_Event *event)
{
    if (event->type == SDL_CONTROLLERDEVICEADDED && input->controller == NULL) {
        open_first_controller(input);
    } else if (event->type == SDL_CONTROLLERDEVICEREMOVED && input->controller != NULL) {
        SDL_Joystick *joystick = SDL_GameControllerGetJoystick(input->controller);
        if (event->cdevice.which == SDL_JoystickInstanceID(joystick)) {
            stk_input_close(input);
            open_first_controller(input);
        }
    }
}

static float read_axis(SDL_GameController *controller, SDL_GameControllerAxis axis)
{
    return SDL_GameControllerGetAxis(controller, axis) / 32767.0f;
}

/* The dead zone is a circle, and movement outside it is stretched to start from zero.
   This keeps small steering corrections smooth instead of jumping to 0.15. */
static void read_stick(SDL_GameController *controller, SDL_GameControllerAxis x_axis,
                       SDL_GameControllerAxis y_axis, float *x, float *y)
{
    float raw_x = read_axis(controller, x_axis);
    float raw_y = -read_axis(controller, y_axis); /* SDL counts down as positive. */
    float distance = sqrtf(raw_x * raw_x + raw_y * raw_y);

    if (distance <= STICK_DEAD_ZONE) {
        *x = 0.0f;
        *y = 0.0f;
        return;
    }

    float new_distance = fminf((distance - STICK_DEAD_ZONE) / (1.0f - STICK_DEAD_ZONE), 1.0f);
    *x = raw_x / distance * new_distance;
    *y = raw_y / distance * new_distance;
}

static float read_trigger(SDL_GameController *controller, SDL_GameControllerAxis axis)
{
    float raw = read_axis(controller, axis);
    return fmaxf((raw - TRIGGER_DEAD_ZONE) / (1.0f - TRIGGER_DEAD_ZONE), 0.0f);
}

static void read_controller(StkInput *input)
{
    SDL_GameController *controller = input->controller;

    read_stick(controller, SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY,
               &input->left_x, &input->left_y);
    read_stick(controller, SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY,
               &input->right_x, &input->right_y);
    input->left_trigger = read_trigger(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
    input->right_trigger = read_trigger(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);

    for (int i = 0; i < SDL_CONTROLLER_BUTTON_MAX; i++) {
        input->buttons[i] = SDL_GameControllerGetButton(controller, (SDL_GameControllerButton)i);
    }
}

/* Held keys act as a fully pushed stick, trigger or button, on top of the controller. */
static void apply_keyboard(StkInput *input)
{
    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    bool left = keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT];
    bool right = keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT];

    if (left || right) {
        input->left_x = (float)right - (float)left;
        input->left_y = 0.0f;
    }
    bool look_x = keys[SDL_SCANCODE_J] || keys[SDL_SCANCODE_L];
    bool look_y = keys[SDL_SCANCODE_I] || keys[SDL_SCANCODE_K];
    if (look_x || look_y) {
        input->right_x = (float)keys[SDL_SCANCODE_L] - (float)keys[SDL_SCANCODE_J];
        input->right_y = (float)keys[SDL_SCANCODE_I] - (float)keys[SDL_SCANCODE_K];
    }
    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) input->right_trigger = 1.0f;
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) input->left_trigger = 1.0f;
    if (keys[SDL_SCANCODE_SPACE]) input->buttons[SDL_CONTROLLER_BUTTON_A] = true;
    if (keys[SDL_SCANCODE_LSHIFT]) input->buttons[SDL_CONTROLLER_BUTTON_X] = true;
    if (keys[SDL_SCANCODE_RETURN]) input->buttons[SDL_CONTROLLER_BUTTON_START] = true;
}

void stk_input_update(StkInput *input)
{
    SDL_GameController *controller = input->controller;

    *input = (StkInput){ 0 };
    input->controller = controller;

    if (controller != NULL) {
        read_controller(input);
    }
    apply_keyboard(input);
}

void stk_input_close(StkInput *input)
{
    if (input->controller != NULL) {
        SDL_GameControllerClose(input->controller);
        input->controller = NULL;
    }
}
