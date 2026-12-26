#include "stk_car_sounds.h"

#include <math.h>

#define FULL_TURN 6.2831853f

/* High enough to stand clear of the engine. */
#define SQUEAL_HZ 690.0f
#define SQUEAL_RISE_HZ 190.0f /* Added in a full slide. */
#define SQUEAL_SPREAD_HZ 52.0f /* How far the note wanders. Narrower sounds more like a whistle. */
#define SQUEAL_FOLLOW_SECONDS 0.06f

#define THUD_HZ 48.0f
#define THUD_DROP_HZ 75.0f /* The note starts this much higher and falls. */
#define THUD_DROP_SECONDS 0.04f
#define THUD_FADE_SECONDS 0.13f
#define THUD_ATTACK_SECONDS 0.002f

/* Moves value towards wanted, and finishes at 0 instead of leaving tiny numbers, which are slow for the processor. */
static float follow_value(float value, float wanted, float part_of_gap)
{
    value += (wanted - value) * part_of_gap;
    return value < 0.00001f && wanted == 0.0f ? 0.0f : value;
}

/* Random values from -1 to 1. */
static float next_noise(unsigned int *noise)
{
    *noise = *noise * 1664525u + 1013904223u;
    return (float)(*noise >> 16) / 32767.5f - 1.0f;
}

/* The part of the remaining gap to close each sample, to follow a value in about this many seconds. */
static float follow_part(float seconds, float sample_seconds)
{
    return 1.0f - expf(-sample_seconds / seconds);
}

void stk_tyre_squeal_generate(StkTyreSqueal *squeal, float amount, float volume,
                              float *samples, int sample_count, int samples_per_second)
{
    float sample_seconds = 1.0f / (float)samples_per_second;
    float follow = follow_part(SQUEAL_FOLLOW_SECONDS, sample_seconds);

    /* Noise fed into something that rings, like rubber catching and slipping on the road. */
    float turn = FULL_TURN * (SQUEAL_HZ + SQUEAL_RISE_HZ * amount) * sample_seconds;
    float keep = expf(-0.5f * FULL_TURN * SQUEAL_SPREAD_HZ * sample_seconds);
    float again = 2.0f * keep * cosf(turn);
    float feed = 2.0f * sinf(turn) * sqrtf(1.0f - keep * keep); /* Keeps the ringing at about the same strength. */

    for (int i = 0; i < sample_count; i++) {
        squeal->amount = follow_value(squeal->amount, amount, follow);

        float noise = next_noise(&squeal->noise);
        float ringing = again * squeal->ringing[0] - keep * keep * squeal->ringing[1] + feed * noise;
        squeal->ringing[1] = squeal->ringing[0];
        squeal->ringing[0] = ringing;
        squeal->scrub += (noise - squeal->scrub) * 0.08f;

        samples[i] = tanhf(ringing * 1.2f + squeal->scrub * 0.8f) * squeal->amount * volume;
    }
}

void stk_thud_hit(StkThud *thud, float strength)
{
    if (strength > thud->strength) {
        thud->strength = strength;
        thud->seconds = 0.0f;
    }
}

void stk_thud_generate(StkThud *thud, float volume, float *samples, int sample_count, int samples_per_second)
{
    float sample_seconds = 1.0f / (float)samples_per_second;
    float attack = follow_part(THUD_ATTACK_SECONDS, sample_seconds);
    float fade = follow_part(THUD_FADE_SECONDS, sample_seconds);

    for (int i = 0; i < sample_count; i++) {
        thud->level = follow_value(thud->level, thud->strength, attack);
        thud->strength = follow_value(thud->strength, 0.0f, fade);

        float falling = expf(-thud->seconds / THUD_DROP_SECONDS);
        thud->wave += (THUD_HZ + THUD_DROP_HZ * falling) * sample_seconds;
        thud->wave -= floorf(thud->wave);
        thud->crunch += (next_noise(&thud->noise) - thud->crunch) * 0.12f;
        thud->seconds += sample_seconds;

        /* The crunch dies away first, leaving the low note. */
        float sound = 1.3f * sinf(thud->wave * FULL_TURN) + 2.5f * thud->crunch * (0.15f + 0.85f * falling);
        samples[i] = tanhf(sound) * thud->level * volume;
    }
}
