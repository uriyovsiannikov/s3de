#pragma once
#include <math.h>

typedef struct { float x,y,z; } Vec3;
typedef struct { Vec3 v; float w; } Quat;

static inline Vec3 vadd(Vec3 a,Vec3 b) {
    return (Vec3){a.x+b.x,a.y+b.y,a.z+b.z};
}
static inline Vec3 vscale(Vec3 v,float s) {
    return (Vec3){v.x*s,v.y*s,v.z*s};
}
static inline float dot3(Vec3 a,Vec3 b) {
    return a.x*b.x+a.y*b.y+a.z*b.z;
}
static inline Vec3 cross3(Vec3 a,Vec3 b) {
    return (Vec3){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
static inline Vec3 unit3(Vec3 v) {
    float n=sqrtf(dot3(v,v));
    return n>0?vscale(v,1/n):(Vec3){0};
}
static inline Quat axis_angle(Vec3 axis,float angle) {
    if(!dot3(axis,axis)) return (Quat){{0},1};
    return (Quat){vscale(unit3(axis),sinf(angle*.5f)),cosf(angle*.5f)};
}
static inline Quat compose(Quat a,Quat b) {
    Vec3 v=vadd(vscale(a.v,b.w),vscale(b.v,a.w));
    return (Quat){vadd(v,cross3(a.v,b.v)),a.w*b.w-dot3(a.v,b.v)};
}
static inline Vec3 rotate3(Quat q,Vec3 v) {
    Vec3 t=vscale(cross3(q.v,v),2);
    return vadd(v,vadd(vscale(t,q.w),cross3(q.v,t)));
}
