#pragma once
#include "convex.h"
#include "terrain.h"

typedef struct { float friction,restitution; } PhysicalMaterial;
typedef struct {
    Convex shape;
    Vec3 velocity,angular_velocity,inverse_inertia;
    float inverse_mass;
    PhysicalMaterial material;
    unsigned layer,mask;
    float idle;
    bool sleeping;
} RigidBody;

// Mass zero makes a static body. Hull inertia uses its enclosing local box.
bool rigid_init(RigidBody *,Convex,float mass,PhysicalMaterial);
void rigid_wake(RigidBody *);
void rigid_impulse(RigidBody *,Vec3 world_point,Vec3 impulse);

typedef enum { JOINT_BALL, JOINT_DISTANCE, JOINT_SPRING, JOINT_HINGE } JointType;
typedef struct {
    JointType type;
    unsigned a,b;
    Vec3 anchor_a,anchor_b; // Local offsets
    Vec3 axis_a,axis_b;     // Local hinge axes
    float length,stiffness,damping;
} RigidJoint;

typedef struct {
    RigidBody *bodies;
    unsigned count;
    RigidJoint *joints;
    unsigned joint_count;
    Vec3 gravity;
    HeightFn height;
    void *height_context;
    PhysicalMaterial ground;
    bool continuous;
} RigidScene;
// Use a fixed timestep. Height samples can run concurrently on worker threads.
bool rigid_step(RigidScene *,Jobs *,float dt);

enum { RAGDOLL_BODIES=10, RAGDOLL_JOINTS=9 };
typedef struct {
    RigidBody bodies[RAGDOLL_BODIES];
    RigidJoint joints[RAGDOLL_JOINTS];
} Ragdoll;
bool ragdoll_init(Ragdoll *,Vec3 feet,float height,float mass);

typedef struct {
    Vec3 mount;
    float radius,travel,spring,damping,grip;
    float steering,drive,brake;
} Wheel;
bool wheel_step(RigidBody *,Wheel,HeightFn,void *,float dt);
bool buoyancy_step(RigidBody *,float water_y,float density,float gravity,float drag,float dt);
bool fracture_box(const RigidBody *,float impact,float strength,RigidBody fragments[8]);
