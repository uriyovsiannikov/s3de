#pragma once
#include "s3de/ai.h"
typedef struct {
    Vec3 center;
    unsigned adjacent[3],parent,slot;
    float cost,score;
    bool slope_ok,blocked,closed;
} Triangle;
struct NavMesh {
    NavSettings config;
    Triangle *faces;
    unsigned revision,count,*heap,*chain,used;
};
unsigned nav_face(const NavMesh *,Vec3);
static inline bool passable(const Triangle *t) { return t->slope_ok && !t->blocked; }
static inline float nav_distance(Vec3 a,Vec3 b) {
    Vec3 d=vadd(a,vscale(b,-1));
    return sqrtf(dot3(d,d));
}
