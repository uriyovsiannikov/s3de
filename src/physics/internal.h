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
bool sweep(const Physics *,Vec3 origin,Vec3 half,Vec3 dir,float limit,unsigned skip,RayHit *);

enum { MAX_CONTACTS=8 };
#define CONTACT_GAP .0001f
bool penetration(const Physics *,Vec3 center,Vec3 half,unsigned skip,RayHit *hit);
