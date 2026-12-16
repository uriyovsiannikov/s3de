#pragma once
#include "vector.h"
#include <xmmintrin.h>

typedef struct { float m[4][4]; } Mat4;
typedef struct { Vec3 position; float yaw,pitch; } Camera;

static inline Quat orientation(Camera c) {
    return compose(axis_angle((Vec3){0,1,0},c.yaw),axis_angle((Vec3){1,0,0},-c.pitch));
}
// Row vectors, left-handed coordinates, +Z forward.
static inline Mat4 view_matrix(Camera c) {
    Quat q=orientation(c);
    Vec3 x=rotate3(q,(Vec3){1,0,0});
    Vec3 y=rotate3(q,(Vec3){0,1,0});
    Vec3 z=rotate3(q,(Vec3){0,0,1});
    return (Mat4){{{x.x,y.x,z.x,0},{x.y,y.y,z.y,0},{x.z,y.z,z.z,0},
        {-dot3(x,c.position),-dot3(y,c.position),-dot3(z,c.position),1}}};
}
static inline Vec3 transform_point(const Mat4 *m,Vec3 p) {
    __m128 a=_mm_mul_ps(_mm_loadu_ps(m->m[0]),_mm_set1_ps(p.x));
    __m128 b=_mm_mul_ps(_mm_loadu_ps(m->m[1]),_mm_set1_ps(p.y));
    __m128 c=_mm_mul_ps(_mm_loadu_ps(m->m[2]),_mm_set1_ps(p.z));
    float result[4];
    _mm_storeu_ps(result,_mm_add_ps(_mm_add_ps(a,b),_mm_add_ps(c,_mm_loadu_ps(m->m[3]))));
    return (Vec3){result[0],result[1],result[2]};
}
