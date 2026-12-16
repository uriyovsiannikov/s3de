#pragma once
#include "renderer.h"
#include "physics.h"

typedef enum {
    VIEW_FINAL, VIEW_NORMALS, VIEW_DEPTH, VIEW_LIGHTS, VIEW_SHADOW, VIEW_AO,
    VIEW_BLOOM, VIEW_HIZ, VIEW_CONTACT, VIEW_COUNT
} DebugView;
void debug_view(Renderer *,DebugView);

bool debug_reserve(Renderer *,unsigned lines);
bool debug_line(Renderer *,Vec3 start,Vec3 end,Vec3 color);
bool debug_screen_line(Renderer *,Vec3 start,Vec3 end,Vec3 color);
bool debug_box(Renderer *,Aabb,Vec3 color);
unsigned debug_physics(Renderer *,const Physics *,bool colliders,bool tree);
