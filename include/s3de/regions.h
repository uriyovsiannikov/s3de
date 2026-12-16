#pragma once
#include "terrain.h"
typedef struct Regions Regions;
typedef struct { double x,y,z; } GlobalPoint;
typedef struct { float height,river,road,moisture; } LandSample;
typedef struct { double x,z; float radius,delta; } LandEdit;
Regions *regions_create(Arena *,unsigned seed);
LandSample regions_sample(const Regions *,double x,double z);
bool regions_edit(Regions *,LandEdit);
bool regions_save(const Regions *,const wchar_t *);
bool regions_load(Regions *,const wchar_t *);

// Tick from the render thread. Always pair a region set with the same renderer/world.
// Keep the camera in global space and derive its view with regions_local after ticking.
bool regions_tick(Regions *,Renderer *,World *,GlobalPoint eye);
bool regions_busy(const Regions *);
Vec3 regions_local(const Regions *,GlobalPoint);
GlobalPoint regions_origin(const Regions *);
void regions_clear(Regions *,Renderer *,World *);
