#pragma once
#include "physics.h"

enum { AUDIO_RATE=48000, AUDIO_GROUPS=8 };
typedef struct {
    const unsigned char *data;
    unsigned frames,rate,channels,bits;
    bool floating;
    const void *mapping;
} Wave;
// Decoding borrows the input. File streams use demand-paged mappings.
// Stop playback before unmapping with wave_close.
bool wave_decode(Wave *,const void *,size_t bytes);
bool wave_open(Wave *,const wchar_t *);
void wave_close(Wave *);
float wave_sample(const Wave *,unsigned frame,unsigned channel);

typedef struct Audio Audio;
typedef enum { SOUND_WAVE, SOUND_SINE, SOUND_NOISE, SOUND_CHIRP } SoundType;
typedef struct {
    SoundType type;
    const Wave *wave;
    unsigned group;
    float gain,hz,seconds;
    bool loop,spatial;
    Vec3 position,velocity;
} Sound;
typedef struct { Vec3 position,velocity,right; } AudioListener;

Audio *audio_create(Arena *,unsigned voices);
unsigned audio_play(Audio *,Sound); // Zero means no voice available.
void audio_stop(Audio *,unsigned id);
bool audio_move(Audio *,unsigned id,Vec3 position,Vec3 velocity);
bool audio_group(Audio *,unsigned group,float gain,float reverb);
void audio_listener(Audio *,AudioListener,const Physics *);
void audio_mix(Audio *,float *stereo,unsigned frames);

typedef struct AudioDevice AudioDevice;
// Open, pump and close on the same thread. A missing device returns NULL.
AudioDevice *audio_open(Arena *,Audio *);
bool audio_pump(AudioDevice *);
void audio_close(AudioDevice *);
