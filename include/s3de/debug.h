#pragma once
#include "renderer.h"

typedef enum {
    VIEW_FINAL, VIEW_NORMALS, VIEW_DEPTH, VIEW_LIGHTS, VIEW_SHADOW, VIEW_AO,
    VIEW_BLOOM, VIEW_HIZ, VIEW_COUNT
} DebugView;
void debug_view(Renderer *,DebugView);
