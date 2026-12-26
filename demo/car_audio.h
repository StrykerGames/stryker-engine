#ifndef CAR_AUDIO_H
#define CAR_AUDIO_H

#include <SDL_audio.h>
#include "stk_car_sounds.h"
#include "stk_engine_sound.h"

typedef struct CarAudioSettings {
    StkEngineSoundSettings engine;
    float squeal_volume; /* 0 to 1. */
    float thud_volume;   /* 0 to 1. */
} CarAudioSettings;

/* Mixes the car's sounds and plays them through SDL2. SDL asks for samples on its own thread, so the sound stays
   steady even when a frame is late. Do not move or copy it between start and stop, because that thread holds its
   address. */
typedef struct CarAudio {
    SDL_AudioDeviceID device; /* 0 if there is no sound. */
    CarAudioSettings settings;

    /* Shared with the audio thread. Only change them through the functions below. */
    StkEngineTone engine;
    StkTyreSqueal squeal;
    StkThud thud;
    float rpm;
    float throttle;
    float slide;
} CarAudio;

/* Without a working sound device, prints the reason and carries on in silence. */
void car_audio_start(CarAudio *audio, const CarAudioSettings *settings);

/* throttle and slide run from 0 to 1. */
void car_audio_set(CarAudio *audio, float rpm, float throttle, float slide);

/* Plays a thud. strength runs from 0 to 1. */
void car_audio_hit(CarAudio *audio, float strength);

/* Call before SDL_Quit. */
void car_audio_stop(CarAudio *audio);

#endif
