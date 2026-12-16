#pragma once
#include "renderer.h"

typedef float (*HeightFn)(float x,float z,void *context);
typedef struct Terrain Terrain;
Terrain *terrain_create(Arena *,HeightFn,void *context);
bool terrain_stream(Terrain *,Renderer *,World *,Jobs *,Vec3 eye);
void terrain_clear(Terrain *,Renderer *,World *);
unsigned terrain_tiles(const Terrain *);
unsigned terrain_generated(const Terrain *);

// The height callback and its context must be thread safe. Call terrain_clear
// before destroying the world, renderer, height context or terrain arena.
bool terrain_tick(Terrain *,Renderer *,World *,Vec3 eye,unsigned uploads);
bool terrain_busy(const Terrain *);
