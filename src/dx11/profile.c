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

AssetMemory renderer_memory(const Renderer *r) {
    AssetMemory s={.atlas_bytes=r->allocated_layers*TEX_SIZE*TEX_SIZE*4};
    for(unsigned i=0;i<r->mesh_count;i++) {
        if(r->meshes[i].vertices) s.meshes++;
        s.mesh_bytes+=r->meshes[i].bytes;
    }
    for(unsigned i=0;i<r->layers;i++) if(r->occupied[i]) s.layers++;
    return s;
}
