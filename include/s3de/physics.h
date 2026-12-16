#pragma once
#include "world.h"

typedef struct Physics Physics;
typedef struct { Vec3 min,max; } Aabb;
typedef struct { Entity entity; Vec3 point,normal; float distance; } RayHit;

Aabb body_bounds(Affine transform,Vec3 half);

Physics *physics_create(Arena *,World *);
bool physics_sync(Physics *);

bool raycast(const Physics *,Vec3 origin,Vec3 direction,float distance,RayHit *hit);

#define PHYSICS_DT (1.0f/120.0f)
void physics_step(Physics *,Vec3 gravity);

typedef struct {
    Vec3 center,half,velocity;
    bool grounded;
} Character;

bool character_step(const Physics *,Character *,Vec3 walk,float jump_speed,float gravity);
