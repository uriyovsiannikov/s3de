#pragma once
#include "arena.h"
#include "material.h"

enum { CAPACITY=4096, MAX_LIGHTS=64, POSITION=1, BOX=2, LIGHT=4 };
typedef struct { Vec3 color; float radius; } Light;
typedef struct { Vec3 size; float yaw; Vec3 color; } Box;
typedef struct { unsigned id, generation; } Entity;
typedef struct {
    unsigned next[CAPACITY], generation[CAPACITY], mask[CAPACITY], head;
    Vec3 position[CAPACITY];
    Box box[CAPACITY];
    unsigned mesh[CAPACITY];
    Material material[CAPACITY];
    Light light[CAPACITY];
} World;
World *world_create(Arena *);
Entity spawn(World *, Vec3);
bool alive(const World *, Entity);
void despawn(World *, Entity);
