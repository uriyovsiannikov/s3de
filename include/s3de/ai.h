#pragma once
#include "terrain.h"
#include "physics.h"

typedef struct NavMesh NavMesh;
typedef struct { Vec3 origin; unsigned width,depth; float cell,min_y,max_slope; } NavSettings;
NavMesh *nav_build(Arena *,NavSettings,HeightFn,void *context);
bool nav_block(NavMesh *,unsigned x,unsigned z,bool blocked);
bool nav_walkable(const NavMesh *,Vec3 point);
