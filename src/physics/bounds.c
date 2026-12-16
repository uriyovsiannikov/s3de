#include "bounds.h"
#include <xmmintrin.h>

static __m128 axis_span(Vec3 v,float h) {
    __m128 axis=_mm_setr_ps(v.x,v.y,v.z,0);
    return _mm_mul_ps(_mm_andnot_ps(_mm_set1_ps(-0.f),axis),_mm_set1_ps(h));
}
Aabb body_bounds(Affine a,Vec3 half) {
    __m128 xy=_mm_add_ps(axis_span(a.x,half.x),axis_span(a.y,half.y));
    __m128 span=_mm_add_ps(xy,axis_span(a.z,half.z));
    __m128 p=_mm_setr_ps(a.position.x,a.position.y,a.position.z,0);
    float lo[4],hi[4];
    _mm_storeu_ps(lo,_mm_sub_ps(p,span));
    _mm_storeu_ps(hi,_mm_add_ps(p,span));
    return (Aabb){{lo[0],lo[1],lo[2]},{hi[0],hi[1],hi[2]}};
}
