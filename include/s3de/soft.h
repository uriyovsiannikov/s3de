#pragma once
#include "terrain.h"
typedef struct { Vec3 point,last; float weight; } SoftPoint;
typedef struct { unsigned a,b; float rest; bool torn; } SoftLink;
typedef struct {
    SoftPoint *points;
    SoftLink *links;
    unsigned count,link_count;
} SoftBody;
// Use depth 1 for a hanging sheet. Set point weight to zero to pin it.
SoftBody *soft_create(Arena *,Vec3 start,unsigned width,unsigned height,unsigned depth,float spacing);
bool soft_step(SoftBody *,Vec3 acceleration,float dt,float tear_ratio,HeightFn,void *);
