#pragma once
#include "convex.h"
#include "terrain.h"

typedef struct { float friction,restitution; } PhysicalMaterial;
typedef struct {
    Convex shape;
    Vec3 velocity,angular_velocity,inverse_inertia;
    float inverse_mass;
    PhysicalMaterial material;
} RigidBody;

// Mass zero makes a static body. Hull inertia uses its enclosing local box.
bool rigid_init(RigidBody *,Convex,float mass,PhysicalMaterial);
void rigid_impulse(RigidBody *,Vec3 world_point,Vec3 impulse);

typedef enum { JOINT_BALL, JOINT_DISTANCE, JOINT_SPRING, JOINT_HINGE } JointType;
typedef struct {
    JointType type;
    unsigned a,b;
    Vec3 anchor_a,anchor_b; // Local offsets
    Vec3 axis_a,axis_b;     // Local hinge axes
    float length,stiffness,damping;
} RigidJoint;
