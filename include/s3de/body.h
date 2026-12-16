#pragma once
#include "transform.h"

typedef struct {
    Vec3 half;
    Vec3 velocity;
    float inverse_mass, restitution;
} Body;

static inline bool valid_body(Body b) {
    return finite3(b.half) && b.half.x>0 && b.half.y>0 && b.half.z>0 &&
           finite3(b.velocity) && isfinite(b.inverse_mass) && b.inverse_mass>=0 &&
           b.restitution>=0 && b.restitution<=1;
}
