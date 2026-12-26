#ifndef STK_ENGINE_SOUND_H
#define STK_ENGINE_SOUND_H

/* The sound of a car engine, worked out from speed and throttle. It has two halves, so that they can run on different
   threads: stk_engine_revs_update belongs with the game's updates, and stk_engine_tone_generate with the audio
   output. */

#define STK_ENGINE_MAX_GEARS 8

typedef struct StkEngineSoundSettings {
    int cylinders;    /* More gives a higher, smoother note. */
    float idle_rpm;
    float top_rpm;    /* Reached at the top of each gear. */
    float volume;     /* 0 to 1. */

    /* The gears only shape the sound. They do not change how the car drives. */
    int gear_count;   /* 1 to STK_ENGINE_MAX_GEARS. */
    float gear_top_mph[STK_ENGINE_MAX_GEARS]; /* Where each gear changes up, lowest first. */
} StkEngineSoundSettings;

/* Start with StkEngineRevs revs = { 0 }; */
typedef struct StkEngineRevs {
    int gear;  /* 0 is first gear. */
    float rpm; /* Worked out by stk_engine_revs_update. */
} StkEngineRevs;

/* Call once per fixed update. speed is in metres per second, forwards or backwards. throttle runs from 0 to 1. */
void stk_engine_revs_update(StkEngineRevs *revs, const StkEngineSoundSettings *settings, float speed, float throttle);

/* Where the sound has got to, so each block of samples carries on from the last.
   Start with StkEngineTone tone = { 0 }; */
typedef struct StkEngineTone {
    float cycle;    /* 0 to 1 through one engine cycle, in which every cylinder fires once. */
    float rpm;      /* These follow the values asked for smoothly, so changes do not click. */
    float throttle;
    float loudness;
    float rush;     /* Softened noise. */
    unsigned int noise;
} StkEngineTone;

/* Fills samples with the next part of the sound: one channel, each from -1 to 1. */
void stk_engine_tone_generate(StkEngineTone *tone, const StkEngineSoundSettings *settings, float rpm, float throttle,
                              float *samples, int sample_count, int samples_per_second);

#endif
