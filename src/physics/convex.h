#pragma once
#include "s3de/convex.h"

static inline Vec3 diff(Vec3 a,Vec3 b) { return vadd(a,vscale(b,-1)); }
static inline Vec3 neg(Vec3 a) { return vscale(a,-1); }
static inline float len2(Vec3 a) { return dot3(a,a); }
static inline Vec3 unrotate(Quat q,Vec3 v) {
    return rotate3((Quat){neg(q.v),q.w},v);
}
typedef struct { Vec3 p,a; } Support;
static inline Support support(const Convex *a,const Convex *b,Vec3 d) {
    Vec3 p=convex_support(a,d);
    return (Support){diff(p,convex_support(b,neg(d))),p};
}
bool gjk(const Convex *,const Convex *,Support simplex[4],Vec3 *axis);
