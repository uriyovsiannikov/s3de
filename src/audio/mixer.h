#pragma once
#include "s3de/audio.h"

typedef struct {
    Sound sound;
    unsigned id,seed;
    double cursor;
    float pan,volume,pitch,filter[2],lowpass;
} Voice;
typedef struct { float gain,send; } Bus;
struct Audio {
    Voice *voices;
    unsigned count,serial;
    Bus buses[AUDIO_GROUPS];
    float left[1499],right[1747];
    unsigned l,r;
};
