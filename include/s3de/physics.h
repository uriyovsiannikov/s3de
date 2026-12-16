#pragma once
#include "world.h"

typedef struct Physics Physics;
typedef struct { Vec3 min,max; } Aabb;
typedef struct { Entity entity; Vec3 point,normal; float distance; } RayHit;

Aabb body_bounds(Affine transform,Vec3 half);
