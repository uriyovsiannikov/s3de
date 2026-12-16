#pragma once
#include "s3de/physics.h"

static inline Vec3 sub3(Vec3 a,Vec3 b) {
    return (Vec3){a.x-b.x,a.y-b.y,a.z-b.z};
}
static inline float component(Vec3 v,unsigned axis) {
    return axis==0?v.x:axis==1?v.y:v.z;
}
static inline Vec3 axis_vector(unsigned axis,float sign) {
    return (Vec3){axis==0?sign:0,axis==1?sign:0,axis==2?sign:0};
}
static inline Aabb merge_bounds(Aabb a,Aabb b) {
    return (Aabb){{fminf(a.min.x,b.min.x),fminf(a.min.y,b.min.y),fminf(a.min.z,b.min.z)},
                  {fmaxf(a.max.x,b.max.x),fmaxf(a.max.y,b.max.y),fmaxf(a.max.z,b.max.z)}};
}
static inline Aabb expand_bounds(Aabb b,Vec3 half) {
    return (Aabb){sub3(b.min,half),vadd(b.max,half)};
}
