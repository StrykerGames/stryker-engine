/* A small complete game: drive a car on an endless grid, with the camera behind it.
   Right trigger to go, left trigger to brake and reverse, left stick to steer. Or use the keys W, S, A and D. */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "stk_basic_drawing.h"
#include "stk_follow_camera.h"
#include "stk_input.h"
#include "stk_model.h"
#include "stk_sun_light.h"
#include "stk_units.h"
#include "stk_vehicle.h"

#define UPDATE_SECONDS (1.0f / 60.0f)

static const StkVehicleSettings car_settings = {
    .top_speed_mph = 160.0f,
    .acceleration_mph_per_second = 20.0f,
    .braking_mph_per_second = 45.0f,
    .rolling_mph_per_second = 3.0f,
    .reverse_mph = 30.0f,
    .reverse_acceleration_mph_per_second = 15.0f,
    .turn_radius_feet = 30.0f,
    .cornering_mph_per_second = 45.0f,
    .steering_seconds = 0.25f,
    .drift_start_mph = 40.0f,
    .drift_angle_degrees = 35.0f,
    .drift_swing_seconds = 0.3f,
    .drift_cornering_mph_per_second = 60.0f,
    .drift_slowing_mph_per_second = 8.0f,
};

static const StkFollowCameraSettings camera_settings = {
    .distance_feet = 20.0f,
    .height_feet = 6.0f,
    .look_down_degrees = 9.0f,
    .swing_seconds = 0.25f,
    .view_degrees = 60.0f,
    .fast_view_degrees = 75.0f,
    .fast_mph = 160.0f,
};

/* Everything on the graphics card. */
typedef struct Drawing {
    StkBasicDrawing basic; /* For the grid. */
    StkSunDrawing sun;     /* For the car. */
    StkMesh car;
} Drawing;

/* Loads the car as one plain mesh. The demo shows how to use the materials in the file too. */
static bool create_car_mesh(StkMesh *mesh, StkError *error)
{
    StkModel model;
    if (!stk_model_load_obj(&model, MODEL_PATH, error)) {
        return false;
    }
    StkSunVertex *vertices = malloc((size_t)model.vertex_count * sizeof *vertices);
    if (vertices != NULL) {
        for (int i = 0; i < model.vertex_count; i++) {
            const StkModelVertex *from = &model.vertices[i];
            vertices[i] = (StkSunVertex){ from->position, from->normal, from->u, from->v };
        }
        *mesh = stk_sun_create_mesh(vertices, model.vertex_count);
    } else {
        stk_error_set(error, "Not enough memory for the car");
    }

    bool worked = vertices != NULL;
    free(vertices); /* The graphics card has its own copy now. */
    stk_model_free(&model);
    return worked;
}

/* Leaves nothing to stop if it fails. */
static bool start_drawing(Drawing *drawing, StkError *error)
{
    if (!stk_graphics_start(SDL_GL_GetProcAddress, error) || !stk_basic_start(&drawing->basic, error)) {
        return false;
    }
    if (!stk_sun_start(&drawing->sun, error)) {
        stk_basic_stop(&drawing->basic);
        return false;
    }
    if (!create_car_mesh(&drawing->car, error)) {
        stk_sun_stop(&drawing->sun);
        stk_basic_stop(&drawing->basic);
        return false;
    }
    stk_sun_set(&drawing->sun, (StkSun){
        .direction = { 0.4f, 0.8f, 0.45f },
        .sun_color = { 0.65f, 0.65f, 0.65f },
        .sky_color = { 0.35f, 0.35f, 0.35f },
    });
    return true;
}

static void stop_drawing(Drawing *drawing)
{
    stk_mesh_delete(&drawing->car);
    stk_sun_stop(&drawing->sun);
    stk_basic_stop(&drawing->basic);
}

static void draw(const Drawing *drawing, const StkVehicle *car, const StkFollowCamera *follow, int width, int height)
{
    const StkVec3 sky = { 0.10f, 0.14f, 0.28f };
    const StkSunMaterial paint = { .color = { 0.9f, 0.2f, 0.1f }, .shine_color = { 0.6f, 0.6f, 0.6f }, .sharpness = 8 };

    /* Each step turns one space into the next: car, world, camera, window. The first step goes last. */
    StkMat4 car_to_world = stk_mat4_multiply(stk_mat4_translation(car->position), stk_mat4_rotation_y(car->heading));
    StkMat4 camera_to_window = stk_mat4_perspective(follow->view_angle, (float)width / (float)height, 0.1f, 1000.0f);
    StkMat4 world_to_window = stk_mat4_multiply(camera_to_window, stk_camera_view(follow->camera));

    /* The grid moves with the car in whole steps of its 100 ft lines, so it never runs out. */
    float step = stk_feet_to_metres(100.0f);
    StkVec3 grid = { roundf(car->position.x / step) * step, 0.0f, roundf(car->position.z / step) * step };

    stk_graphics_begin_frame(width, height, sky.x, sky.y, sky.z);
    stk_basic_draw_grid(&drawing->basic, sky, stk_mat4_multiply(world_to_window, stk_mat4_translation(grid)));
    stk_sun_set_camera(&drawing->sun, follow->camera.position);
    stk_sun_draw(&drawing->sun, &drawing->car, NULL, paint, car_to_world, world_to_window);
}

static void play(SDL_Window *window, const Drawing *drawing)
{
    StkInput input = { 0 };
    StkVehicle car = { 0 };
    StkFollowCamera follow = { 0 };
    stk_follow_camera_update(&follow, &camera_settings, car.position, car.heading, car.speed, 0.0f);

    /* Updates always cover the same time, so the car drives the same on every PC. For the smoothest picture, also
       blend between the last two updates, as the demo does. */
    Uint64 previous_time = SDL_GetPerformanceCounter();
    float waiting_seconds = 0.0f;
    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            stk_input_handle_event(&input, &event);
            running = running && event.type != SDL_QUIT;
        }
        stk_input_update(&input);

        Uint64 time = SDL_GetPerformanceCounter();
        waiting_seconds += (float)(time - previous_time) / (float)SDL_GetPerformanceFrequency();
        waiting_seconds = fminf(waiting_seconds, 0.25f); /* Skips ahead after a long pause. */
        previous_time = time;

        for (; waiting_seconds >= UPDATE_SECONDS; waiting_seconds -= UPDATE_SECONDS) {
            StkVehicleControls controls = { input.right_trigger, input.left_trigger, input.left_x };
            stk_vehicle_update(&car, &car_settings, controls, UPDATE_SECONDS);
            stk_follow_camera_update(&follow, &camera_settings, car.position, car.heading, car.speed, UPDATE_SECONDS);
        }

        int width;
        int height;
        SDL_GL_GetDrawableSize(window, &width, &height);
        draw(drawing, &car, &follow, width, height);
        SDL_GL_SwapWindow(window);
    }
    stk_input_close(&input);
}

int main(void)
{
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "Could not start SDL: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);

    StkError error = { 0 };
    Drawing drawing;
    bool started = false;
    SDL_Window *window = SDL_CreateWindow("Small Stryker Engine game", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          1280, 720, SDL_WINDOW_OPENGL);
    SDL_GLContext gl_context = window != NULL ? SDL_GL_CreateContext(window) : NULL;
    if (gl_context == NULL) {
        stk_error_set(&error, "Could not open a window with OpenGL 3.3: %s", SDL_GetError());
    } else {
        started = start_drawing(&drawing, &error);
    }

    if (started) {
        SDL_GL_SetSwapInterval(1); /* Wait for the display before showing each frame. */
        play(window, &drawing);
        stop_drawing(&drawing);
    } else {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Small Stryker Engine game", error.text, NULL);
    }

    if (gl_context != NULL) SDL_GL_DeleteContext(gl_context);
    if (window != NULL) SDL_DestroyWindow(window);
    SDL_Quit();
    return started ? 0 : 1;
}
