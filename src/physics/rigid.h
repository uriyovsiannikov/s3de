#pragma once
#include "s3de/rigid.h"
#include "convex.h"

static inline Vec3 inertia(const RigidBody *b,Vec3 v) {
    Vec3 p=unrotate(b->shape.rotation,v),i=b->inverse_inertia;
    return rotate3(b->shape.rotation,(Vec3){p.x*i.x,p.y*i.y,p.z*i.z});
}
static inline Vec3 speed_at(const RigidBody *b,Vec3 point) {
    return vadd(b->velocity,cross3(b->angular_velocity,diff(point,b->shape.center)));
}
static inline float response(const RigidBody *b,Vec3 point,Vec3 direction) {
    Vec3 torque=cross3(diff(point,b->shape.center),direction);
    return b->inverse_mass+dot3(torque,inertia(b,torque));
}

void resolve_contact(RigidBody *,RigidBody *,Contact);
void terrain_contact(RigidBody *,HeightFn,void *,PhysicalMaterial);

void solve_joint(RigidBody *,const RigidJoint *,float dt);

void rigid_move(RigidScene *,float dt);
