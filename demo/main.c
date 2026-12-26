#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SDL_MAIN_HANDLED /* Keep our own main() instead of SDL's replacement. */
#include <SDL.h>
#include <SDL_opengl.h> /* Brings in windows.h too. */

#include "stk_basic_drawing.h"
#include "stk_camera.h"
#include "car_audio.h"
#include "stk_collision.h"
#include "stk_engine_sound.h"
#include "stk_error.h"
#include "fly_camera.h"
#include "stk_follow_camera.h"
#include "stk_graphics.h"
#include "stk_image.h"
#include "stk_input.h"
#include "stk_math3d.h"
#include "stk_model.h"
#include "stk_smoke.h"
#include "stk_sparks.h"
#include "stk_sun_light.h"
#include "timer.h"
#include "stk_units.h"
#include "stk_vehicle.h"

#define UPDATES_PER_SECOND 60
#define UPDATE_SECONDS (1.0 / UPDATES_PER_SECOND)

/* After a long stall, drop the extra time instead of running a burst of catch-up updates. */
#define MAX_FRAME_SECONDS 0.25

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720

/* Temporary: refresh the speed and input shown in the title bar 10 times a second. */
#define INPUT_DISPLAY_UPDATES (UPDATES_PER_SECOND / 10)

/* Used only when the display is not pacing the frames, so the loop does not use a whole CPU core. */
#define FRAME_SLEEP_MS 1

/* ASSET_FOLDER is set in CMakeLists.txt. */
#define MODEL_PATH ASSET_FOLDER "/test_car.obj"
#define TEXTURE_PATH ASSET_FOLDER "/test_car.bmp"

/* Blender writes colours as amounts of light. Screens need this power of them, or they look too dark. */
#define SCREEN_COLOR_POWER (1.0f / 2.2f)

/* The grid is moved in whole steps of its brighter lines, so it never runs out and does not seem to move. */
#define GRID_STEP_FEET 100.0f

/* Temporary: a box partly in the way of the car, which knocks it aside. It slides back afterwards. */
#define OBSTACLE_AHEAD_FEET 150.0f
#define OBSTACLE_RIGHT_FEET 4.0f
#define OBSTACLE_SIZE_FEET 3.0f
#define OBSTACLE_RETURN_MPH 1.0f

/* Temporary: one wall beside the start and one across the end of it. They meet in a corner. */
#define WALL_COUNT 2
#define WALL_THICKNESS_FEET 3.0f
#define WALL_HEIGHT_FEET 6.0f

/* The camera stays this far from walls. It looks for them along a line from this height at the middle of the car. */
#define CAMERA_WALL_GAP_FEET 1.0f
#define CAMERA_SIGHT_FEET 2.0f

/* Wall hits slower than the first make no thud, and at the second it is as loud as it gets. */
#define THUD_START_MPH 3.0f
#define THUD_FULL_MPH 60.0f

/* Sliding tyres are loudest at this speed and above. */
#define SQUEAL_FULL_MPH 30.0f

/* Where the back tyres of the test car touch the ground, measured from its middle. */
#define BACK_TYRE_SIDE_FEET 2.7f
#define BACK_TYRE_BEHIND_FEET 4.4f

/* Smoke starts at this part of a full drift, and moves with this part of the speed of the car. */
#define SMOKE_START_SLIDE 0.15f
#define SMOKE_CARRIED_PART 0.35f

/* Scraping along a wall makes sparks above this speed, one more per update for each step of speed above it. */
#define SPARKS_START_MPH 10.0f
#define SPARKS_STEP_MPH 20.0f

/* A hit adds this many for each mph into the wall, up to a limit. */
#define SPARKS_PER_HIT_MPH 1.0f
#define SPARKS_HIT_MOST 60.0f

/* They start between these heights, keep this part of the speed of the car, and leave the wall at this speed. */
#define SPARKS_LOW_FEET 0.8f
#define SPARKS_HIGH_FEET 2.2f
#define SPARKS_CARRIED_PART 0.6f
#define SPARKS_AWAY_MPH 7.0f

/* The side of the car lies flat against a wall if its two nearest corners are this close to equally near. */
#define FLAT_AGAINST_WALL_FEET 0.15f

/* A push that points along a side of the wall by more than this part, about 6 degrees, touches the face at its end. */
#define WALL_FACE_PART 0.1f

/* Places tested in each pixel to smooth edges. More is smoother and slower. */
#define EDGE_SAMPLES 4

/* How far the front wheels are seen to turn: at a standstill, at speed, and at most while drifting. */
#define WHEEL_STEER_DEGREES 28.0f
#define WHEEL_STEER_FAST_DEGREES 8.0f
#define WHEEL_STEER_FAST_MPH 100.0f
#define WHEEL_STEER_MOST_DEGREES 35.0f
#define PI 3.14159265358979

#define NEAR_DISTANCE_M 0.1f
#define FAR_DISTANCE_M 1000.0f

/* First guesses, to be tuned by feel. */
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
    .wall_scrape = 0.5f,
};

static const StkVec3 sky_color = { 0.10f, 0.14f, 0.28f };
static const StkSunMaterial wall_material = { .color = { 1.0f, 1.0f, 1.0f } };

static const StkSmokeSettings smoke_settings = {
    .color = { 0.80f, 0.80f, 0.82f },
    .opacity = 0.60f,
    .life_seconds = 1.5f,
    .start_size_feet = 1.2f,
    .end_size_feet = 6.0f,
    .rise_mph = 1.5f,
};

static const StkSparkSettings spark_settings = {
    .hot_color = { 1.0f, 0.90f, 0.60f },
    .cool_color = { 1.0f, 0.35f, 0.05f },
    .life_seconds = 0.7f,
    .spread_mph = 9.0f,
    .width_feet = 0.10f,
    .streak_seconds = 0.035f,
    .ground_feet = 0.0f,
};

static const CarAudioSettings sound_settings = {
    .engine = {
        .cylinders = 4,
        .idle_rpm = 900.0f,
        .top_rpm = 6500.0f,
        .volume = 0.15f,
        .gear_count = 5,
        .gear_top_mph = { 40.0f, 70.0f, 100.0f, 130.0f, 160.0f },
    },
    .squeal_volume = 0.065f,
    .thud_volume = 0.35f,
};

static const StkFollowCameraSettings camera_settings = {
    .distance_feet = 20.0f,
    .height_feet = 6.0f,
    .look_down_degrees = 9.0f,
    .close_height_feet = 11.0f,
    .close_look_down_degrees = 35.0f,
    .return_seconds = 0.4f,
    .swing_seconds = 0.25f,
    .view_degrees = 60.0f,
    .fast_view_degrees = 75.0f,
    .fast_mph = 160.0f,
};

/* Temporary: shows the speed and live input in the title bar until text can be drawn. */
static void show_status(SDL_Window *window, const StkVehicle *car, const StkInput *input)
{
    char title[256];
    char pressed[128] = "";
    const char *name = "keyboard only";

    if (input->controller != NULL) {
        name = SDL_GameControllerName(input->controller);
        if (name == NULL) name = "unnamed controller";
    }
    for (int i = 0; i < SDL_CONTROLLER_BUTTON_MAX; i++) {
        if (input->buttons[i]) {
            size_t used = strlen(pressed);
            snprintf(pressed + used, sizeof pressed - used, " %s",
                     SDL_GameControllerGetStringForButton((SDL_GameControllerButton)i));
        }
    }

    snprintf(title, sizeof title,
             "Stryker Engine | %.0f mph%s | drift %.0f | L %+.2f %+.2f | R %+.2f %+.2f | LT %.2f RT %.2f |%s | %s",
             stk_metres_per_second_to_mph(fabsf(car->speed)), car->speed < 0.0f ? " reverse" : "",
             fabsf(car->slide) * 180.0f / 3.14159265f, input->left_x, input->left_y, input->right_x, input->right_y,
             input->left_trigger, input->right_trigger, pressed, name);
    SDL_SetWindowTitle(window, title);
}

/* A loaded model on the graphics card: one mesh for each part, because each can have a different material. */
typedef struct DrawnPart {
    StkMesh mesh;
    StkSunMaterial material;
    float wheel_radius; /* In metres. 0 if this is not part of a wheel. */
    StkVec3 wheel_middle;
} DrawnPart;

typedef struct DrawnModel {
    DrawnPart *parts; /* Owned here. */
    int part_count;
} DrawnModel;

static StkVec3 screen_color(StkVec3 light)
{
    return (StkVec3){ powf(light.x, SCREEN_COLOR_POWER), powf(light.y, SCREEN_COLOR_POWER),
                   powf(light.z, SCREEN_COLOR_POWER) };
}

/* True for an object such as "wheel_front_left" or "WheelFL". */
static bool is_wheel_name(const char *name)
{
    return SDL_strncasecmp(name, "wheel", 5) == 0;
}

/* Fills in where the wheel turns, from the space the whole object takes up. */
static void find_wheel(DrawnPart *drawn, const StkModel *model, int object)
{
    StkVec3 low = { INFINITY, INFINITY, INFINITY };
    StkVec3 high = { -INFINITY, -INFINITY, -INFINITY };

    for (int i = 0; i < model->part_count; i++) {
        StkModelPart part = model->parts[i];
        for (int j = 0; part.object == object && j < part.vertex_count; j++) {
            StkVec3 position = model->vertices[part.first_vertex + j].position;
            low = (StkVec3){ fminf(low.x, position.x), fminf(low.y, position.y), fminf(low.z, position.z) };
            high = (StkVec3){ fmaxf(high.x, position.x), fmaxf(high.y, position.y), fmaxf(high.z, position.z) };
        }
    }
    drawn->wheel_middle = stk_vec3_multiply(stk_vec3_add(low, high), 0.5f);
    drawn->wheel_radius = (high.y - low.y) * 0.5f;
}

/* Turns loaded data into the form sun_light draws. Returns false if memory runs out, leaving nothing to delete. */
static bool create_drawn_model(DrawnModel *drawn, const StkModel *model, StkError *error)
{
    StkSunVertex *vertices = malloc((size_t)model->vertex_count * sizeof *vertices);
    DrawnPart *parts = malloc((size_t)model->part_count * sizeof *parts);
    if (vertices == NULL || parts == NULL) {
        stk_error_set(error, "Not enough memory to prepare the model");
        free(vertices);
        free(parts);
        return false;
    }

    for (int i = 0; i < model->vertex_count; i++) {
        const StkModelVertex *from = &model->vertices[i];
        vertices[i] = (StkSunVertex){ from->position, from->normal, from->u, from->v };
    }
    for (int i = 0; i < model->part_count; i++) {
        StkModelPart part = model->parts[i];
        parts[i] = (DrawnPart){
            .mesh = stk_sun_create_mesh(vertices + part.first_vertex, part.vertex_count),
            .material = { .color = { 1.0f, 1.0f, 1.0f } },
        };
        if (part.object >= 0 && is_wheel_name(model->objects[part.object].name)) {
            find_wheel(&parts[i], model, part.object);
        }
        if (part.material >= 0) {
            const StkModelMaterial *material = &model->materials[part.material];
            parts[i].material = (StkSunMaterial){
                .color = screen_color(material->color),
                .shine_color = material->shine_color,
                .sharpness = material->shine_sharpness,
            };
        }
    }
    free(vertices); /* The graphics card has its own copy now. */
    *drawn = (DrawnModel){ parts, model->part_count };
    return true;
}

static void delete_drawn_model(DrawnModel *drawn)
{
    for (int i = 0; i < drawn->part_count; i++) {
        stk_mesh_delete(&drawn->parts[i].mesh);
    }
    free(drawn->parts);
    *drawn = (DrawnModel){ 0 };
}

/* Temporary: walls to hit until there is a track. */
typedef struct Wall {
    StkBox box;
    StkMesh mesh;
} Wall;

/* Makes an upright wall standing on the ground. middle is on the ground too. Delete the mesh when finished. */
static Wall create_wall(StkVec3 middle, float width, float height, float length)
{
    /* Each side has a facing direction and two directions along it, in the order that makes "across" x "up" face
       out. */
    static const StkVec3 sides[5][3] = {
        { { 1, 0, 0 }, { 0, 0, -1 }, { 0, 1, 0 } },
        { { -1, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 } },
        { { 0, 0, 1 }, { 1, 0, 0 }, { 0, 1, 0 } },
        { { 0, 0, -1 }, { -1, 0, 0 }, { 0, 1, 0 } },
        { { 0, 1, 0 }, { 1, 0, 0 }, { 0, 0, -1 } },
    };
    static const float corners[6][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } };
    StkSunVertex vertices[5 * 6]; /* The underside is never seen. */

    for (int side = 0; side < 5; side++) {
        for (int i = 0; i < 6; i++) {
            StkVec3 point =
                stk_vec3_add(sides[side][0], stk_vec3_add(stk_vec3_multiply(sides[side][1], corners[i][0]),
                                                          stk_vec3_multiply(sides[side][2], corners[i][1])));
            vertices[side * 6 + i] = (StkSunVertex){
                .position = { point.x * width / 2.0f, (point.y + 1.0f) * height / 2.0f, point.z * length / 2.0f },
                .normal = sides[side][0],
            };
        }
    }

    /* The collision box also reaches as far below the ground, so sideways is always the shortest way out. */
    return (Wall){
        .box = { stk_mat4_translation(middle), { width / 2.0f, height, length / 2.0f } },
        .mesh = stk_sun_create_mesh(vertices, 5 * 6),
    };
}

static StkMat4 car_to_world(StkVec3 position, float heading)
{
    return stk_mat4_multiply(stk_mat4_translation(position), stk_mat4_rotation_y(heading));
}

/* Which way the front wheels point compared with the car, in radians. Positive is left. */
static float front_wheel_angle(const StkVehicle *car)
{
    /* Less at speed, where real drivers barely turn the wheel. */
    float part_of_fast = fminf(stk_metres_per_second_to_mph(fabsf(car->speed)) / WHEEL_STEER_FAST_MPH, 1.0f);
    float angle =
        -car->steering * stk_degrees_to_radians(stk_blend(WHEEL_STEER_DEGREES, WHEEL_STEER_FAST_DEGREES, part_of_fast));

    /* In a drift they keep pointing the way the car travels, which looks like steering into the slide. */
    float most = stk_degrees_to_radians(WHEEL_STEER_MOST_DEGREES);
    return fmaxf(-most, fminf(angle - car->slide, most));
}

/* Turns a wheel about its own middle. rolled is how far the car has driven, in metres. */
static StkMat4 turn_wheel(const DrawnPart *part, double rolled, float steer_angle)
{
    StkVec3 middle = part->wheel_middle;
    /* Only the part of a turn matters. Rolling forward takes the top of the wheel towards negative z. */
    float roll_angle = -(float)fmod(rolled / part->wheel_radius, 2.0 * PI);
    StkMat4 turn = stk_mat4_rotation_x(roll_angle);

    if (middle.z < 0.0f) { /* A front wheel. */
        turn = stk_mat4_multiply(stk_mat4_rotation_y(steer_angle), turn);
    }
    return stk_mat4_multiply(stk_mat4_translation(middle),
                             stk_mat4_multiply(turn, stk_mat4_translation(stk_vec3_multiply(middle, -1.0f))));
}

/* Adds one puff behind each back tyre. */
static void add_tyre_smoke(StkSmoke *smoke, const StkVehicle *car, StkVec3 velocity, float amount)
{
    StkMat4 to_world = car_to_world(car->position, car->heading);

    for (int side = -1; side <= 1; side += 2) {
        StkVec3 tyre = { (float)side * stk_feet_to_metres(BACK_TYRE_SIDE_FEET), stk_feet_to_metres(0.5f),
                      stk_feet_to_metres(BACK_TYRE_BEHIND_FEET) };
        StkMat4 placed = stk_mat4_multiply(to_world, stk_mat4_translation(tyre));
        stk_smoke_add(smoke, (StkVec3){ placed.m[12], placed.m[13], placed.m[14] },
                      stk_vec3_multiply(velocity, SMOKE_CARRIED_PART), amount);
    }
}

/* The place on the surface of a wall that touches something near point. away points out of the wall, with length 1. */
static StkVec3 nearest_on_wall(const StkBox *wall, StkVec3 point, StkVec3 away, float height)
{
    const float *m = wall->to_world.m;
    StkVec3 middle = { m[12], m[13], m[14] };
    StkVec3 offset = stk_vec3_subtract(point, middle);
    StkVec3 nearest = middle;
    const float half_size[3] = { wall->half_size.x, wall->half_size.y, wall->half_size.z };

    /* Seen from above. Each side of the box has its own direction, stored as a column of the matrix. */
    for (int i = 0; i < 3; i += 2) {
        StkVec3 side = { m[i * 4], m[i * 4 + 1], m[i * 4 + 2] };
        float facing = stk_vec3_dot(away, side);
        float along;
        if (fabsf(facing) > WALL_FACE_PART) {
            /* This face is touched. If two are, it is a corner. */
            along = facing > 0.0f ? half_size[i] : -half_size[i];
        } else {
            along = fmaxf(-half_size[i], fminf(stk_vec3_dot(offset, side), half_size[i]));
        }
        nearest = stk_vec3_add(nearest, stk_vec3_multiply(side, along));
    }
    nearest.y = height;
    return nearest;
}

/* Adds sparks where the car touches a wall. away points from the wall to the car, with length 1. */
static void add_wall_sparks(StkSparks *sparks, const StkBox *wall, const StkBox *car_box, StkVec3 away,
                            StkVec3 velocity, int count)
{
    /* Find the two corners of the car nearest to the wall, seen from above. */
    const float *m = car_box->to_world.m;
    StkVec3 nearest[2] = { 0 };
    float distance[2] = { INFINITY, INFINITY };
    for (int i = 0; i < 4; i++) {
        float x = i & 1 ? car_box->half_size.x : -car_box->half_size.x;
        float z = i & 2 ? car_box->half_size.z : -car_box->half_size.z;
        StkVec3 corner = { m[12] + m[0] * x + m[8] * z, 0.0f, m[14] + m[2] * x + m[10] * z };
        float corner_distance = stk_vec3_dot(corner, away);
        if (corner_distance < distance[0]) {
            nearest[1] = nearest[0];
            distance[1] = distance[0];
            nearest[0] = corner;
            distance[0] = corner_distance;
        } else if (corner_distance < distance[1]) {
            nearest[1] = corner;
            distance[1] = corner_distance;
        }
    }

    /* One corner touches, or the whole side between two. */
    bool flat = distance[1] - distance[0] < stk_feet_to_metres(FLAT_AGAINST_WALL_FEET);
    StkVec3 from = nearest_on_wall(wall, nearest[0], away, stk_feet_to_metres(SPARKS_LOW_FEET));
    StkVec3 to = nearest_on_wall(wall, nearest[flat ? 1 : 0], away, stk_feet_to_metres(SPARKS_HIGH_FEET));

    velocity = stk_vec3_add(stk_vec3_multiply(velocity, SPARKS_CARRIED_PART),
                            stk_vec3_multiply(away, stk_mph_to_metres_per_second(SPARKS_AWAY_MPH)));
    stk_sparks_add(sparks, &spark_settings, from, to, velocity, count);
}

/* Follows the way the car travels, so a drift shows its side, and keeps walls from blocking the view. */
static void follow_car(StkFollowCamera *follow, const StkVehicle *car, const Wall *walls, int wall_count, float seconds)
{
    stk_follow_camera_update(follow, &camera_settings, car->position, car->heading - car->slide, car->speed, seconds);

    StkVec3 car_middle = stk_vec3_add(car->position, (StkVec3){ 0.0f, stk_feet_to_metres(CAMERA_SIGHT_FEET), 0.0f });
    StkVec3 farthest = stk_follow_camera_farthest(follow, &camera_settings, car->position);
    float clear_part = 1.0f;
    for (int i = 0; i < wall_count; i++) {
        float part;
        if (stk_box_meets_line(&walls[i].box, stk_feet_to_metres(CAMERA_WALL_GAP_FEET), car_middle, farthest, &part)) {
            clear_part = fminf(clear_part, part);
        }
    }
    stk_follow_camera_keep_clear(follow, &camera_settings, car->position, clear_part, seconds);
}

/* Opens the window and starts OpenGL in it. Each pixel is tested in several places, called samples, and shows their
   average, which smooths the edges of shapes. 0 turns that off. Returns false if this PC cannot do it. */
static bool open_window(SDL_Window **window, SDL_GLContext *gl_context, int samples)
{
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, samples > 0 ? 1 : 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);

    *window = SDL_CreateWindow("Stryker Engine", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_OPENGL);
    if (*window == NULL) {
        return false;
    }
    *gl_context = SDL_GL_CreateContext(*window);
    if (*gl_context == NULL) {
        SDL_DestroyWindow(*window);
        return false;
    }
    return true;
}

/* Shows a message in its own small window, because a finished game has no console to print to. */
static void show_error(const StkError *error)
{
    fprintf(stderr, "%s\n", error->text);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Stryker Engine", error->text, NULL);
}

#ifdef ASSETS_BESIDE_PROGRAM
/* Lets a release find its assets folder, whichever folder it was started from. */
static void go_to_program_folder(void)
{
    wchar_t path[1024];
    DWORD length = GetModuleFileNameW(NULL, path, 1024);
    if (length == 0 || length >= 1024) {
        return; /* Too long to use. Loading the model then reports the problem. */
    }
    wchar_t *last_slash = wcsrchr(path, L'\\');
    if (last_slash != NULL) {
        last_slash[1] = L'\0'; /* Keeps the slash, so the top of a drive works too. */
        SetCurrentDirectoryW(path);
    }
}
#endif

/* Give the path of an OBJ file to drive that model instead of the test car. It is drawn in the plain colours of its
   materials, without an image. */
int main(int argument_count, char *arguments[])
{
    StkError error = { 0 };

    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        stk_error_set(&error, "Could not start SDL: %s", SDL_GetError());
        show_error(&error);
        return 1;
    }

    /* OpenGL 3.3 core: modern shader-based drawing that nearly every PC supports. */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    SDL_Window *window;
    SDL_GLContext gl_context;
    if (!open_window(&window, &gl_context, EDGE_SAMPLES) && !open_window(&window, &gl_context, 0)) {
        stk_error_set(&error, "Could not open a window with OpenGL 3.3: %s", SDL_GetError());
        show_error(&error);
        SDL_Quit();
        return 1;
    }
    int samples = 0;
    SDL_GL_GetAttribute(SDL_GL_MULTISAMPLESAMPLES, &samples);
    printf("OpenGL %s on %s, %d samples per pixel\n", (const char *)glGetString(GL_VERSION),
           (const char *)glGetString(GL_RENDERER), samples);

    StkBasicDrawing basic;
    if (!stk_graphics_start(SDL_GL_GetProcAddress, &error) || !stk_basic_start(&basic, &error)) {
        show_error(&error);
        SDL_GL_DeleteContext(gl_context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    StkSunDrawing sun_drawing;
    if (!stk_sun_start(&sun_drawing, &error)) {
        show_error(&error);
        stk_basic_stop(&basic);
        SDL_GL_DeleteContext(gl_context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    static StkSmoke smoke; /* Static, because it is too large to be comfortable on the stack. */
    if (!stk_smoke_start(&smoke, SDL_GL_GetProcAddress, &error)) {
        show_error(&error);
        stk_sun_stop(&sun_drawing);
        stk_basic_stop(&basic);
        SDL_GL_DeleteContext(gl_context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    static StkSparks sparks; /* Static for the same reason. */
    if (!stk_sparks_start(&sparks, SDL_GL_GetProcAddress, &error)) {
        show_error(&error);
        stk_smoke_stop(&smoke);
        stk_sun_stop(&sun_drawing);
        stk_basic_stop(&basic);
        SDL_GL_DeleteContext(gl_context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    /* High in the sky, to the right and behind the starting camera. */
    stk_sun_set(&sun_drawing, (StkSun){
        .direction = { 0.40f, 0.80f, 0.45f },
        .sun_color = { 0.65f, 0.65f, 0.65f },
        .sky_color = { 0.35f, 0.35f, 0.35f },
    });

#ifdef ASSETS_BESIDE_PROGRAM
    if (argument_count <= 1) {
        go_to_program_folder();
    }
#endif
    const char *model_path = argument_count > 1 ? arguments[1] : MODEL_PATH;
    bool has_image = argument_count <= 1;
    StkModel model = { 0 };
    StkImage image = { 0 };
    StkTexture model_texture = { 0 };
    DrawnModel drawn_model = { 0 };
    bool loaded = stk_model_load_obj(&model, model_path, &error)
                  && (!has_image
                      || (stk_image_load_bmp(&image, TEXTURE_PATH, &error)
                          && stk_texture_create(&model_texture, image.pixels, image.width, image.height, &error)))
                  && create_drawn_model(&drawn_model, &model, &error);
    stk_image_free(&image); /* The graphics card has its own copy now. */
    if (!loaded) {
        show_error(&error);
        stk_texture_delete(&model_texture);
        stk_model_free(&model);
        stk_sparks_stop(&sparks);
        stk_smoke_stop(&smoke);
        stk_sun_stop(&sun_drawing);
        stk_basic_stop(&basic);
        SDL_GL_DeleteContext(gl_context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    if (error.text[0] != '\0') {
        fprintf(stderr, "Warning: %s\n", error.text); /* Loaded, but something was missing. */
    }
    printf("Loaded %s: %d triangles, %d materials\n", model_path, model.vertex_count / 3, model.material_count);
    StkVec3 model_middle;
    StkVec3 model_half_size;
    stk_model_bounds(&model, &model_middle, &model_half_size);
    stk_model_free(&model);

    float wall_thickness = stk_feet_to_metres(WALL_THICKNESS_FEET);
    float wall_height = stk_feet_to_metres(WALL_HEIGHT_FEET);
    Wall walls[WALL_COUNT] = {
        create_wall((StkVec3){ -stk_feet_to_metres(30.0f), 0.0f, -stk_feet_to_metres(550.0f) },
                    wall_thickness, wall_height, stk_feet_to_metres(1300.0f)),
        create_wall((StkVec3){ stk_feet_to_metres(20.0f), 0.0f, -stk_feet_to_metres(1200.0f) },
                    stk_feet_to_metres(100.0f), wall_height, wall_thickness),
    };

    /* Wait for the display before showing each frame (vsync). Some drivers refuse. */
    bool vsync = SDL_GL_SetSwapInterval(1) == 0;

    StkInput input = { 0 };
    StkVehicle car = { 0 };
    StkVehicle previous_car = car;
    double rolled = 0.0; /* How far the car has driven, in metres, for turning the wheels. Backing up takes it down. */
    double previous_rolled = rolled;
    StkEngineRevs revs = { 0 };
    CarAudio audio;
    car_audio_start(&audio, &sound_settings);
    StkFollowCamera follow = { 0 };
    follow_car(&follow, &car, walls, WALL_COUNT, 0.0f);
    StkFollowCamera previous_follow = follow;
    StkCamera camera = follow.camera; /* The one drawn: normally the follow camera. */
    StkCamera previous_camera = camera;
    float obstacle_half = stk_feet_to_metres(OBSTACLE_SIZE_FEET / 2.0f);
    StkVec3 obstacle_home = { stk_feet_to_metres(OBSTACLE_RIGHT_FEET), obstacle_half,
                              -stk_feet_to_metres(OBSTACLE_AHEAD_FEET) };
    StkVec3 obstacle_position = obstacle_home;
    StkVec3 previous_obstacle_position = obstacle_home;
    StkVec3 obstacle_half_size = { obstacle_half, obstacle_half, obstacle_half };
    bool touching = false;
    bool running = true;
    int updates = 0;
    int frames = 0;
    double unsimulated_seconds = 0.0;
    double start_time = timer_seconds();
    double previous_time = start_time;

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            stk_input_handle_event(&input, &event);
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }
        stk_input_update(&input);

        double current_time = timer_seconds();
        double frame_seconds = current_time - previous_time;
        previous_time = current_time;

        if (frame_seconds > MAX_FRAME_SECONDS) {
            frame_seconds = MAX_FRAME_SECONDS;
        }
        unsimulated_seconds += frame_seconds;

        int updates_before_frame = updates;

        /* Run as many fixed-size updates as the elapsed time covers: none, one or several. */
        while (unsimulated_seconds >= UPDATE_SECONDS) {
            /* Temporary: holding X (Square on a PlayStation controller) flies the camera instead of steering. */
            bool flying = input.buttons[SDL_CONTROLLER_BUTTON_X];

            previous_car = car;
            previous_rolled = rolled;
            StkVehicleControls controls = {
                .throttle = input.right_trigger,
                .brake = input.left_trigger,
                .steering = flying ? 0.0f : input.left_x,
            };
            stk_vehicle_update(&car, &car_settings, controls, (float)UPDATE_SECONDS);
            if (input.buttons[SDL_CONTROLLER_BUTTON_START]) {
                /* Temporary: back to the start. The camera follows at once too. */
                car = (StkVehicle){ 0 };
                previous_car = car;
                follow = (StkFollowCamera){ 0 };
                follow_car(&follow, &car, walls, WALL_COUNT, 0.0f);
                camera = follow.camera;
            }

            StkBox model_box = { .half_size = model_half_size };
            for (int i = 0; i < WALL_COUNT; i++) {
                /* Placed again for each wall, because the one before may have moved the car. */
                model_box.to_world = stk_mat4_multiply(car_to_world(car.position, car.heading),
                                                       stk_mat4_translation(model_middle));
                StkContact wall_contact;
                if (stk_boxes_touch(&walls[i].box, &model_box, &wall_contact)) {
                    float hit_speed =
                        stk_vehicle_hit_wall(&car, &car_settings, wall_contact.direction, wall_contact.depth);
                    float hit_mph = stk_metres_per_second_to_mph(hit_speed);
                    if (hit_mph > THUD_START_MPH) {
                        /* The square root keeps light hits from being too quiet to hear. */
                        car_audio_hit(&audio, sqrtf(fminf(hit_mph / THUD_FULL_MPH, 1.0f)));
                    }

                    /* Moving into the wall at all counts as scraping, if the car also slides along it. */
                    float scrape_mph = stk_metres_per_second_to_mph(fabsf(car.speed));
                    float spark_count = 0.0f;
                    if (hit_mph > 0.0f && scrape_mph > SPARKS_START_MPH) {
                        spark_count = 1.0f + (scrape_mph - SPARKS_START_MPH) / SPARKS_STEP_MPH;
                    }
                    if (hit_mph > THUD_START_MPH) {
                        spark_count += fminf(hit_mph * SPARKS_PER_HIT_MPH, SPARKS_HIT_MOST);
                    }
                    float travel_direction = car.heading - car.slide;
                    StkVec3 velocity = { -sinf(travel_direction) * car.speed, 0.0f,
                                         -cosf(travel_direction) * car.speed };
                    add_wall_sparks(&sparks, &walls[i].box, &model_box, wall_contact.direction, velocity,
                                    (int)spark_count);
                }
            }
            model_box.to_world =
                stk_mat4_multiply(car_to_world(car.position, car.heading), stk_mat4_translation(model_middle));

            rolled += car.speed * UPDATE_SECONDS;

            /* Backing up, the brake is the pedal that drives the engine. */
            float engine_pedal = car.speed < 0.0f ? controls.brake : controls.throttle;
            stk_engine_revs_update(&revs, &sound_settings.engine, car.speed, engine_pedal);
            float slide = fminf(fabsf(car.slide) / stk_degrees_to_radians(car_settings.drift_angle_degrees), 1.0f);
            slide *= fminf(stk_metres_per_second_to_mph(fabsf(car.speed)) / SQUEAL_FULL_MPH, 1.0f);
            car_audio_set(&audio, revs.rpm, engine_pedal, slide);

            if (slide > SMOKE_START_SLIDE) {
                StkVec3 velocity =
                    stk_vec3_multiply(stk_vec3_subtract(car.position, previous_car.position), UPDATES_PER_SECOND);
                add_tyre_smoke(&smoke, &car, velocity, slide);
            }
            stk_smoke_update(&smoke, &smoke_settings, (float)UPDATE_SECONDS);
            stk_sparks_update(&sparks, &spark_settings, (float)UPDATE_SECONDS);

            previous_follow = follow;
            follow_car(&follow, &car, walls, WALL_COUNT, (float)UPDATE_SECONDS);
            previous_camera = camera;
            if (flying) {
                camera_fly(&camera, &input, (float)UPDATE_SECONDS);
            } else {
                camera = follow.camera;
            }

            previous_obstacle_position = obstacle_position;
            StkVec3 way_home = stk_vec3_subtract(obstacle_home, obstacle_position);
            float distance_home = stk_vec3_length(way_home);
            float step = stk_mph_to_metres_per_second(OBSTACLE_RETURN_MPH) * (float)UPDATE_SECONDS;
            /* The last step goes exactly home instead of past it. */
            float part_of_way = distance_home > step ? step / distance_home : 1.0f;
            obstacle_position = stk_vec3_blend(obstacle_position, obstacle_home, part_of_way);

            StkBox obstacle = { stk_mat4_translation(obstacle_position), obstacle_half_size };
            StkContact contact;
            touching = stk_boxes_touch(&model_box, &obstacle, &contact);
            if (touching) {
                StkVec3 push = stk_vec3_multiply(contact.direction, contact.depth);
                obstacle_position = stk_vec3_add(obstacle_position, push);
            }

            unsimulated_seconds -= UPDATE_SECONDS;
            updates++;
        }

        /* The leftover time says how far this frame is between the last two updates.
           Drawing therefore runs up to one update (1/60 s) behind the simulation. */
        float update_fraction = (float)(unsimulated_seconds / UPDATE_SECONDS);
        StkVec3 drawn_position = stk_vec3_blend(previous_car.position, car.position, update_fraction);
        float drawn_heading = stk_blend(previous_car.heading, car.heading, update_fraction);
        double drawn_rolled = previous_rolled + (rolled - previous_rolled) * update_fraction;
        float drawn_wheel_angle = stk_blend(front_wheel_angle(&previous_car), front_wheel_angle(&car), update_fraction);
        StkMat4 model_to_world = car_to_world(drawn_position, drawn_heading);
        StkCamera drawn_camera = stk_camera_blend(previous_camera, camera, update_fraction);
        float view_angle = stk_blend(previous_follow.view_angle, follow.view_angle, update_fraction);
        StkVec3 drawn_obstacle = stk_vec3_blend(previous_obstacle_position, obstacle_position, update_fraction);

        if (updates / INPUT_DISPLAY_UPDATES != updates_before_frame / INPUT_DISPLAY_UPDATES) {
            show_status(window, &car, &input);
        }

        /* From the world to the window: move the world in front of the camera, then apply perspective. */
        StkMat4 perspective = stk_mat4_perspective(view_angle, (float)WINDOW_WIDTH / WINDOW_HEIGHT,
                                                   NEAR_DISTANCE_M, FAR_DISTANCE_M);
        StkMat4 world_to_camera = stk_camera_view(drawn_camera);
        StkMat4 world_to_window = stk_mat4_multiply(perspective, world_to_camera);

        int width;
        int height;
        SDL_GL_GetDrawableSize(window, &width, &height);
        stk_graphics_begin_frame(width, height, sky_color.x, sky_color.y, sky_color.z);
        float grid_step = stk_feet_to_metres(GRID_STEP_FEET);
        StkVec3 grid_position = {
            .x = roundf(drawn_position.x / grid_step) * grid_step,
            .z = roundf(drawn_position.z / grid_step) * grid_step,
        };
        stk_basic_draw_grid(&basic, sky_color, stk_mat4_multiply(world_to_window, stk_mat4_translation(grid_position)));
        stk_sun_set_camera(&sun_drawing, drawn_camera.position);
        for (int i = 0; i < drawn_model.part_count; i++) {
            const DrawnPart *part = &drawn_model.parts[i];
            StkMat4 part_to_world = model_to_world;
            if (part->wheel_radius > 0.0f) {
                part_to_world = stk_mat4_multiply(model_to_world, turn_wheel(part, drawn_rolled, drawn_wheel_angle));
            }
            stk_sun_draw(&sun_drawing, &part->mesh, has_image ? &model_texture : NULL, part->material,
                         part_to_world, world_to_window);
        }
        for (int i = 0; i < WALL_COUNT; i++) {
            stk_sun_draw(&sun_drawing, &walls[i].mesh, NULL, wall_material, walls[i].box.to_world, world_to_window);
        }
        StkVec3 outline_color = touching ? (StkVec3){ 1.0f, 0.2f, 0.2f } : (StkVec3){ 0.3f, 1.0f, 0.4f };
        StkMat4 model_box_to_world = stk_mat4_multiply(model_to_world, stk_mat4_translation(model_middle));
        stk_basic_draw_box_outline(&basic, model_half_size, outline_color,
                                   stk_mat4_multiply(world_to_window, model_box_to_world));
        stk_basic_draw_box_outline(&basic, obstacle_half_size, outline_color,
                                   stk_mat4_multiply(world_to_window, stk_mat4_translation(drawn_obstacle)));
        stk_smoke_draw(&smoke, &smoke_settings, world_to_camera, perspective);
        stk_sparks_draw(&sparks, &spark_settings, world_to_camera, perspective,
                        (1.0f - update_fraction) * (float)UPDATE_SECONDS);
        SDL_GL_SwapWindow(window);
        frames++;

        /* A minimised window may not wait for the display. */
        if (!vsync || (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED)) {
            timer_sleep_ms(FRAME_SLEEP_MS);
        }
    }

    printf("%d updates, %d frames, %.2f real seconds\n", updates, frames, timer_seconds() - start_time);

    car_audio_stop(&audio);
    stk_input_close(&input);
    for (int i = 0; i < WALL_COUNT; i++) {
        stk_mesh_delete(&walls[i].mesh);
    }
    delete_drawn_model(&drawn_model);
    stk_texture_delete(&model_texture);
    stk_sparks_stop(&sparks);
    stk_smoke_stop(&smoke);
    stk_sun_stop(&sun_drawing);
    stk_basic_stop(&basic);
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
