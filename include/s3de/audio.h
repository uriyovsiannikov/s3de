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
