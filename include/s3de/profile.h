#pragma once
#include "mesh.h"

typedef struct {
    double gather_ms,submit_ms,present_ms;
    unsigned submitted,visible,draws,triangles,lights,post_draws,indirect;
} FrameStats;
FrameStats renderer_stats(const Renderer *);
