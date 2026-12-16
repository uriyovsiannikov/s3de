#include "internal.h"

double cpu_ms(void) {
    LARGE_INTEGER ticks,freq;
    QueryPerformanceCounter(&ticks);
    QueryPerformanceFrequency(&freq);
    return 1000.0*ticks.QuadPart/freq.QuadPart;
}
FrameStats renderer_stats(const Renderer *r) {
    return r->stats;
}
