#pragma once
#include "bounds.h"

typedef struct {
    Aabb bounds;
    unsigned left,right,parent;
    Entity entity;
} Node;
typedef struct { unsigned id; float key; } Split;

struct Physics {
    World *world;
    unsigned count,used;
    Node nodes[2*CAPACITY];
    unsigned leaf[CAPACITY];
    Split order[CAPACITY];
};
void bvh_refit(Physics *,unsigned id);
