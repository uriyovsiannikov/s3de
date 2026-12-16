#pragma once
#include "s3de.h"

typedef struct {
    Terrain *terrain;
    Placement *items;
    Background foliage;
    unsigned seed,trees,grass;
    int x,z;
    float time,weather;
} Valley;

float alpine_height(float x,float z,void *);
float valley_random(int x,int z,unsigned seed);
bool forest(Valley *,Renderer *,int x,int z);
bool village(Renderer *,World *);
bool valley_create(Valley *,Arena *,Renderer *,World *);
bool valley_frame(Valley *,Renderer *,World *,Jobs *,Camera,float dt);
static inline Camera viewpoint(void) { return (Camera){{-2,12,-32},.19f,-.1f}; }
