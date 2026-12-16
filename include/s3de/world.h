#pragma once
#include "arena.h"
#include "jobs.h"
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
    unsigned *signatures,*entities;
    unsigned begin[ARCHETYPES+1];
    unsigned *render_ids,render_count;
    unsigned *light_ids,light_count;
} Archetypes;
typedef struct { const unsigned *ids; unsigned count; } EntityRange;
typedef struct {
    Archetypes groups;
    unsigned *next,*generation,*mask,head,capacity,limit;
    Transform *local,*cached_local;
    Entity *cached_parent,*parent;
    unsigned char *cached,*state;
    unsigned *path,recomputed;
    Affine *global;
    Box *box;
    unsigned *mesh;
    Surface *surface;
    Material *material;
    Body *body;
    Light *light;
} World;
enum { ECS_CHUNK=1024, ECS_LIMIT=1u<<24 };
World *world_create_limit(Arena *,unsigned limit);
bool world_reserve(World *,unsigned);
bool world_copy(World *dest,const World *src);
void world_reset(World *);
World *world_create(Arena *);
Entity spawn(World *, Vec3);
bool alive(const World *, Entity);
void despawn(World *, Entity);

#define ENTITY_NONE ((Entity){UINT32_MAX,0})
bool set_parent(World *,Entity child,Entity parent);
bool update_transforms(World *);
bool update_transforms_parallel(World *,Jobs *);

bool world_sync(World *);
EntityRange archetype(const World *,unsigned exact_mask);
