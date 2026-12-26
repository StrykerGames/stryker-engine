#include "stk_engine_sound.h"

#include <math.h>
#include "stk_units.h"

#define FULL_TURN 6.2831853f

/* Change down a little below where the gear below changes up, so the gears do not flicker at a steady speed. */
#define CHANGE_DOWN_PART 0.88f

/* At a standstill the clutch slips, so the throttle can still raise the revs by this part of the range. */
#define SLIPPING_REVS_PART 0.35f

/* How quickly the sound follows a change. This also turns a gear change into a quick slide. */
#define FOLLOW_SECONDS 0.05f

#define OVERTONE_COUNT 10

void stk_engine_revs_update(StkEngineRevs *revs, const StkEngineSoundSettings *settings, float speed, float throttle)
{
    float mph = stk_metres_per_second_to_mph(fabsf(speed));

    while (revs->gear < settings->gear_count - 1 && mph > settings->gear_top_mph[revs->gear]) {
        revs->gear++;
    }
    while (revs->gear > 0 && mph < settings->gear_top_mph[revs->gear - 1] * CHANGE_DOWN_PART) {
        revs->gear--;
    }

    /* In gear, the engine turns in step with the wheels. */
    float in_gear = settings->top_rpm * mph / settings->gear_top_mph[revs->gear];
    float slipping = settings->idle_rpm + (settings->top_rpm - settings->idle_rpm) * SLIPPING_REVS_PART * throttle;
    revs->rpm = fminf(fmaxf(in_gear, slipping), settings->top_rpm);
}

/* Random values from -1 to 1. */
static float next_noise(StkEngineTone *tone)
{
    tone->noise = tone->noise * 1664525u + 1013904223u;
    return (float)(tone->noise >> 16) / 32767.5f - 1.0f;
}

void stk_engine_tone_generate(StkEngineTone *tone, const StkEngineSoundSettings *settings, float rpm, float throttle,
                              float *samples, int sample_count, int samples_per_second)
{
    float sample_seconds = 1.0f / (float)samples_per_second;
    float follow = 1.0f - expf(-sample_seconds / FOLLOW_SECONDS);

    /* Whole numbers, so that every wave joins up where one engine cycle meets the next. */
    float half_rate = (float)(settings->cylinders > 1 ? settings->cylinders / 2 : 1);
    float quarter_rate = (float)(settings->cylinders > 3 ? settings->cylinders / 4 : 1);

    if (tone->rpm == 0.0f) {
        tone->rpm = rpm; /* The first call: start at the right note, and fade in from silence. */
    }

    for (int i = 0; i < sample_count; i++) {
        tone->rpm += (rpm - tone->rpm) * follow;
        tone->throttle += (throttle - tone->throttle) * follow;
        float effort = tone->throttle;
        float revs = tone->rpm / settings->top_rpm;
        float loudness = settings->volume * (0.62f + 0.25f * revs + 0.13f * effort);
        tone->loudness += (loudness - tone->loudness) * follow;

        /* One engine cycle takes two turns of the crank. */
        tone->cycle += tone->rpm / 120.0f * sample_seconds;
        tone->cycle -= floorf(tone->cycle);
        float turn = tone->cycle * FULL_TURN;
        float firing = turn * (float)settings->cylinders;

        /* The note is the rate the cylinders fire at. Overtones above it give the bite: more throttle, more
           overtones. */
        float sound = 0.0f;
        float strength = 1.0f;
        for (int overtone = 1; overtone <= OVERTONE_COUNT; overtone++) {
            sound += strength * sinf(firing * (float)overtone + (float)(overtone * overtone));
            strength *= 0.62f + 0.06f * effort;
        }

        /* Cylinders never fire quite evenly, which adds a rumble below the note. It smooths out at high revs. */
        float rumble = 1.0f - 0.6f * revs;
        sound += rumble * (0.55f * sinf(turn * half_rate) + 0.35f * sinf(turn * quarter_rate + 1.0f));

        /* Air rushing through the engine. */
        tone->rush += (next_noise(tone) - tone->rush) * 0.10f;
        sound += tone->rush * (0.15f + 0.9f * effort);

        /* tanh squashes the peaks, which adds grit and keeps the result between -1 and 1. */
        samples[i] = tanhf(sound * 0.8f) * tone->loudness;
    }
}
