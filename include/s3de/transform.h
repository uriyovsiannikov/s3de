#pragma once
#include "vector.h"
#include <stdbool.h>

typedef struct { Vec3 position; Quat rotation; Vec3 scale; } Transform;
typedef struct { Vec3 x,y,z,position; } Affine;

static inline Transform transform_at(Vec3 p) {
    return (Transform){p,{{0},1},{1,1,1}};
}
static inline bool finite3(Vec3 v) {
    return isfinite(v.x) && isfinite(v.y) && isfinite(v.z);
}
static inline bool affine_local(Transform t,Affine *out) {
    Quat q=t.rotation;
    float n=dot3(q.v,q.v)+q.w*q.w;
    if(!(n>0) || !isfinite(n) || !finite3(t.position) || !finite3(t.scale) ||
       t.scale.x<=0 || t.scale.y<=0 || t.scale.z<=0) return false;
    if(q.v.x==0 && q.v.y==0 && q.v.z==0) {
        *out=(Affine){{t.scale.x,0,0},{0,t.scale.y,0},{0,0,t.scale.z},t.position};
        return true;
    }
    float inv=1/sqrtf(n);
    q.v=vscale(q.v,inv);
    q.w*=inv;
    *out=(Affine){rotate3(q,(Vec3){t.scale.x,0,0}),
                  rotate3(q,(Vec3){0,t.scale.y,0}),
                  rotate3(q,(Vec3){0,0,t.scale.z}),t.position};
    return true;
}
static inline Vec3 affine_vector(Affine a,Vec3 v) {
    return vadd(vadd(vscale(a.x,v.x),vscale(a.y,v.y)),vscale(a.z,v.z));
}
static inline Affine affine_join(Affine parent,Affine local) {
    return (Affine){affine_vector(parent,local.x),affine_vector(parent,local.y),
        affine_vector(parent,local.z),vadd(parent.position,affine_vector(parent,local.position))};
}
// Upper bound on the largest singular value via the Gram matrix row sums.
static inline float affine_stretch(Affine a) {
    float xy=fabsf(dot3(a.x,a.y)),xz=fabsf(dot3(a.x,a.z)),yz=fabsf(dot3(a.y,a.z));
    return sqrtf(fmaxf(dot3(a.x,a.x)+xy+xz,
                 fmaxf(dot3(a.y,a.y)+xy+yz,dot3(a.z,a.z)+xz+yz)));
}
