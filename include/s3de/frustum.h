#pragma once
#include <stdbool.h>
#include "vector.h"

// View-space sphere, vertical FOV 90 degrees, infinite far plane.
static inline bool in_frustum(Vec3 p,float radius,float aspect) {
    return p.z+radius>=.1f &&
           fabsf(p.y)<=p.z+1.414214f*radius &&
           fabsf(p.x)<=aspect*p.z+sqrtf(1+aspect*aspect)*radius;
}
