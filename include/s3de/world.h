#pragma once
#include "arena.h"
#include "body.h"
#include "material.h"

#ifndef S3_CAPACITY
#define S3_CAPACITY 4096
#endif
_Static_assert(S3_CAPACITY>=16 && S3_CAPACITY<=32768 && S3_CAPACITY%16==0,"ECS chunk layout");
enum { CAPACITY=S3_CAPACITY, MAX_LIGHTS=64, POSITION=1, BOX=2, LIGHT=4, COLLIDER=8 };
typedef struct { Vec3 color; float radius; } Light;
typedef struct { Vec3 size; float yaw; Vec3 color; } Box;
typedef struct { unsigned id, generation; } Entity;
enum { ARCHETYPES=16 };
typedef struct {
    unsigned signatures[CAPACITY],entities[CAPACITY];
    unsigned begin[ARCHETYPES+1];
    unsigned render_ids[CAPACITY],render_count;
    unsigned light_ids[CAPACITY],light_count;
} Archetypes;
typedef struct { const unsigned *ids; unsigned count; } EntityRange;
typedef struct {
    Archetypes groups;
    unsigned next[CAPACITY], generation[CAPACITY], mask[CAPACITY], head;
    Transform local[CAPACITY],cached_local[CAPACITY];
    Entity cached_parent[CAPACITY];
    unsigned char cached[CAPACITY];
    unsigned recomputed;
    Entity parent[CAPACITY];
    Affine global[CAPACITY];
    Box box[CAPACITY];
    unsigned mesh[CAPACITY];
    Surface surface[CAPACITY];
    Material material[CAPACITY];
    Body body[CAPACITY];
    Light light[CAPACITY];
} World;
void world_reset(World *);
World *world_create(Arena *);
Entity spawn(World *, Vec3);
bool alive(const World *, Entity);
void despawn(World *, Entity);

#define ENTITY_NONE ((Entity){CAPACITY,0})
bool set_parent(World *,Entity child,Entity parent);
bool update_transforms(World *);

bool world_sync(World *);
EntityRange archetype(const World *,unsigned exact_mask);
