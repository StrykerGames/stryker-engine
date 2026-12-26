#ifndef STK_CAR_SOUNDS_H
#define STK_CAR_SOUNDS_H

/* Sounds a car makes besides its engine. Each one fills samples with its next part: one channel, each from -1 to 1.
   To hear several at once, add their samples together. */

/* Sliding tyres. Start with StkTyreSqueal squeal = { 0 }; */
typedef struct StkTyreSqueal {
    float amount;      /* Follows the amount asked for smoothly, so changes do not click. */
    float ringing[2];  /* The last two samples of the ringing rubber. */
    float scrub;       /* Softened noise. */
    unsigned int noise;
} StkTyreSqueal;

/* amount runs from 0, silent, to 1, a full slide. */
void stk_tyre_squeal_generate(StkTyreSqueal *squeal, float amount, float volume,
                              float *samples, int sample_count, int samples_per_second);

/* A heavy hit. Start with StkThud thud = { 0 }; */
typedef struct StkThud {
    float strength; /* What is left of the hit, fading to 0. */
    float level;    /* Follows strength very quickly, so a hit does not click. */
    float seconds;  /* Since the hit. */
    float wave;     /* 0 to 1 through one wave. */
    float crunch;   /* Softened noise. */
    unsigned int noise;
} StkThud;

/* Starts a hit. strength runs from 0 to 1. Ignored while a stronger hit is still sounding. */
void stk_thud_hit(StkThud *thud, float strength);
void stk_thud_generate(StkThud *thud, float volume, float *samples, int sample_count, int samples_per_second);

#endif
