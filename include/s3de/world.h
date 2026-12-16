#pragma once
#include "arena.h"
#include "body.h"
#include "material.h"

enum { CAPACITY=4096, MAX_LIGHTS=64, POSITION=1, BOX=2, LIGHT=4, COLLIDER=8 };
typedef struct { Vec3 color; float radius; } Light;
typedef struct { Vec3 size; float yaw; Vec3 color; } Box;
typedef struct { unsigned id, generation; } Entity;
typedef struct {
    unsigned next[CAPACITY], generation[CAPACITY], mask[CAPACITY], head;
    Transform local[CAPACITY];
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
