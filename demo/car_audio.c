#include "car_audio.h"

#include <math.h>
#include <stdio.h>
#include <SDL.h>

#define SAMPLES_PER_SECOND 48000
#define SAMPLES_PER_BLOCK 512 /* About 11 ms, so the sound keeps up with the controls. */

/* Runs on SDL's audio thread. SDL locks the device around it. */
static void fill_block(void *user_data, Uint8 *bytes, int byte_count)
{
    CarAudio *audio = user_data;
    float *output = (float *)bytes;
    int left = byte_count / (int)sizeof(float);

    while (left > 0) {
        float squeal[SAMPLES_PER_BLOCK];
        float thud[SAMPLES_PER_BLOCK];
        int count = left < SAMPLES_PER_BLOCK ? left : SAMPLES_PER_BLOCK;

        stk_engine_tone_generate(&audio->engine, &audio->settings.engine, audio->rpm, audio->throttle,
                                 output, count, SAMPLES_PER_SECOND);
        stk_tyre_squeal_generate(&audio->squeal, audio->slide, audio->settings.squeal_volume,
                                 squeal, count, SAMPLES_PER_SECOND);
        stk_thud_generate(&audio->thud, audio->settings.thud_volume, thud, count, SAMPLES_PER_SECOND);

        for (int i = 0; i < count; i++) {
            /* Sounds simply add up. The limit only matters if the volumes add up to more than 1. */
            output[i] = fmaxf(-1.0f, fminf(output[i] + squeal[i] + thud[i], 1.0f));
        }
        output += count;
        left -= count;
    }
}

void car_audio_start(CarAudio *audio, const CarAudioSettings *settings)
{
    *audio = (CarAudio){ .settings = *settings, .rpm = settings->engine.idle_rpm };

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "No sound: %s\n", SDL_GetError());
        return;
    }
    const SDL_AudioSpec wanted = {
        .freq = SAMPLES_PER_SECOND,
        .format = AUDIO_F32SYS,
        .channels = 1,
        .samples = SAMPLES_PER_BLOCK,
        .callback = fill_block,
        .userdata = audio,
    };
    /* The last 0 makes SDL convert to whatever the device uses. */
    audio->device = SDL_OpenAudioDevice(NULL, 0, &wanted, NULL, 0);
    if (audio->device == 0) {
        fprintf(stderr, "No sound: %s\n", SDL_GetError());
        return;
    }
    SDL_PauseAudioDevice(audio->device, 0); /* Devices start paused. */
}

void car_audio_set(CarAudio *audio, float rpm, float throttle, float slide)
{
    if (audio->device == 0) {
        return;
    }
    SDL_LockAudioDevice(audio->device);
    audio->rpm = rpm;
    audio->throttle = throttle;
    audio->slide = slide;
    SDL_UnlockAudioDevice(audio->device);
}

void car_audio_hit(CarAudio *audio, float strength)
{
    if (audio->device == 0) {
        return;
    }
    SDL_LockAudioDevice(audio->device);
    stk_thud_hit(&audio->thud, strength);
    SDL_UnlockAudioDevice(audio->device);
}

void car_audio_stop(CarAudio *audio)
{
    if (audio->device != 0) {
        SDL_CloseAudioDevice(audio->device); /* Waits for the audio thread to finish. */
        audio->device = 0;
    }
}
