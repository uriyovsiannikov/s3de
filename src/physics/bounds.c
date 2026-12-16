#include "bounds.h"

static Vec3 absolute(Vec3 v) {
    return (Vec3){fabsf(v.x),fabsf(v.y),fabsf(v.z)};
}
Aabb body_bounds(Affine a,Vec3 half) {
    Vec3 span=vadd(vscale(absolute(a.x),half.x),vscale(absolute(a.y),half.y));
    span=vadd(span,vscale(absolute(a.z),half.z));
    return expand_bounds((Aabb){a.position,a.position},span);
}
