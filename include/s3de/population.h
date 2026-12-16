#pragma once
#include "mesh.h"

typedef struct { Vec3 position; float size; Vec3 color; float yaw; } Placement;
enum { POPULATIONS=8 };
bool population_set(Renderer *,unsigned slot,const MeshVertex *,unsigned nv,
                    const unsigned *indices,unsigned ni,const Placement *,unsigned count);
void population_clear(Renderer *,unsigned slot);
