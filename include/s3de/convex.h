#pragma once
#include "transform.h"

typedef enum { SHAPE_SPHERE, SHAPE_CAPSULE, SHAPE_BOX, SHAPE_HULL } ShapeType;
// Unit quaternion. Capsule extends along local Y by half.y on either side.
// Hull points are borrowed local coordinates. Their convex hull defines the shape.
typedef struct {
    ShapeType type;
    Vec3 center;
    Quat rotation;
    Vec3 half;
    float radius;
    const Vec3 *points;
    unsigned count;
} Convex;
typedef struct { Vec3 normal,point; float depth; } Contact;

bool convex_valid(const Convex *);
Vec3 convex_support(const Convex *,Vec3 direction);

// Normal points from A towards B. Move A by -normal * depth to separate.
bool convex_contact(const Convex *a,const Convex *b,Contact *);
// Sweep A by delta relative to B with fixed orientations. Fraction is in [0,1].
bool convex_sweep(const Convex *a,const Convex *b,Vec3 delta,float *fraction,Contact *);

unsigned convex_manifold(const Convex *,const Convex *,Contact out[4]);
