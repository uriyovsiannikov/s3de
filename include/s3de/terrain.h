#pragma once
#include "renderer.h"

typedef float (*HeightFn)(float x,float z,void *context);
typedef struct Terrain Terrain;
Terrain *terrain_create(Arena *,HeightFn,void *context);
bool terrain_stream(Terrain *,Renderer *,World *,Jobs *,Vec3 eye);
void terrain_clear(Terrain *,Renderer *,World *);
unsigned terrain_tiles(const Terrain *);
unsigned terrain_generated(const Terrain *);
