#pragma once
#include "mesh.h"

typedef struct {
    double gather_ms,submit_ms,present_ms;
    unsigned submitted,visible,draws,triangles,lights,post_draws,indirect;
} FrameStats;
FrameStats renderer_stats(const Renderer *);

enum { PASS_SHADOW, PASS_DEPTH, PASS_LIGHTS, PASS_SHADING, PASS_POST, PASS_COUNT };
typedef struct {
    double cpu[PASS_COUNT],gpu[PASS_COUNT];
    uint64_t frame;
    FrameStats stats;
} Timeline;
Timeline renderer_timeline(const Renderer *);
typedef struct { size_t mesh_bytes,atlas_bytes; unsigned meshes,layers; } AssetMemory;
AssetMemory renderer_memory(const Renderer *);
