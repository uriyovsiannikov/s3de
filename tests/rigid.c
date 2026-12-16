#include "s3de.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

static float floor_height(float x,float z,void *ctx) {
    (void)z;
    return ctx?x*.25f:0;
}
static float gap(RigidBody *b,RigidJoint j) {
    Convex a=b[j.a].shape,c=b[j.b].shape;
    Vec3 p=vadd(a.center,rotate3(a.rotation,j.anchor_a));
    Vec3 q=vadd(c.center,rotate3(c.rotation,j.anchor_b));
    Vec3 d=vadd(p,vscale(q,-1));
    return sqrtf(dot3(d,d));
}
void test_mechanics(void);
void test_rigid(Jobs *jobs) {
    test_mechanics();
    RigidBody b[2];
    Convex ball={.type=SHAPE_SPHERE,.rotation.w=1,.radius=.25f};
    Convex wall={.type=SHAPE_BOX,.rotation.w=1,.half={.02f,3,3},.center={3,0,0}};
    PhysicalMaterial m={.6f,.5f};
    assert(rigid_init(b,ball,1,m) && rigid_init(b+1,wall,0,m));
    rigid_impulse(b,(Vec3){0,.25f,0},(Vec3){1,0,0});
    assert(fabsf(b->angular_velocity.z+10)<.001f);
    b->angular_velocity=(Vec3){0};
    b->velocity.x=720;
    RigidScene scene={.bodies=b,.count=2,.continuous=true};
    assert(rigid_step(&scene,jobs,PHYSICS_DT));
    assert(b->shape.center.x<2.74f && b->velocity.x< -350);
    scene=(RigidScene){.bodies=b,.count=1,.height=floor_height,.gravity={0,-10,0},.ground=m};
    ball.center.y=2;
    assert(rigid_init(b,ball,1,m));
    b->velocity.x=2;
    for(unsigned i=0;i<360;i++) assert(rigid_step(&scene,jobs,PHYSICS_DT));
    assert(fabsf(b->shape.center.y-.25f)<.002f && b->velocity.x<1.9f);
    ball.center=(Vec3){0};
    assert(rigid_init(b,ball,0,m));
    ball.center.x=2;
    assert(rigid_init(b+1,ball,1,m));
    RigidJoint spring={.type=JOINT_SPRING,.a=0,.b=1,.length=1,.stiffness=80,.damping=12};
    scene=(RigidScene){.bodies=b,.count=2,.joints=&spring,.joint_count=1};
    for(unsigned i=0;i<240;i++) assert(rigid_step(&scene,NULL,PHYSICS_DT));
    assert(fabsf(gap(b,spring)-1)<.001f);
    spring.type=JOINT_DISTANCE;
    b[1].velocity.x=5;
    for(unsigned i=0;i<120;i++) assert(rigid_step(&scene,NULL,PHYSICS_DT));
    assert(fabsf(gap(b,spring)-1)<.001f);
    spring=(RigidJoint){.type=JOINT_HINGE,.b=1,.anchor_a={1,0,0},.axis_a={0,1,0},.axis_b={0,1,0}};
    b[1].shape.rotation=axis_angle((Vec3){0,0,1},.5f);
    for(unsigned i=0;i<60;i++) assert(rigid_step(&scene,NULL,PHYSICS_DT));
    Vec3 axis=rotate3(b[1].shape.rotation,spring.axis_b);
    assert(axis.y>.999f && gap(b,spring)<.001f);
    ball.center=(Vec3){0,.3f,0};
    assert(rigid_init(b,ball,1,(PhysicalMaterial){0}));
    scene=(RigidScene){.bodies=b,.count=1,.height=floor_height,.height_context=b,.gravity={0,-10,0}};
    for(unsigned i=0;i<120;i++) assert(rigid_step(&scene,jobs,PHYSICS_DT));
    assert(b->shape.center.x<-.8f && b->shape.center.y-b->shape.center.x*.25f>.24f);
    Ragdoll d;
    assert(ragdoll_init(&d,(Vec3){0,1,0},1.8f,70));
    scene=(RigidScene){.bodies=d.bodies,.count=RAGDOLL_BODIES,.joints=d.joints,
        .joint_count=RAGDOLL_JOINTS,.gravity={0,-10,0},.height=floor_height,.ground=m};
    d.bodies[0].velocity.z=1;
    for(unsigned i=0;i<240;i++) assert(rigid_step(&scene,jobs,PHYSICS_DT));
    for(unsigned i=0;i<RAGDOLL_JOINTS;i++) assert(gap(d.bodies,d.joints[i])<.05f);
    for(unsigned i=0;i<RAGDOLL_BODIES;i++) assert(d.bodies[i].shape.center.y>0);
    puts("Rigid CCD, inertia, friction, joints, terrain and ragdoll OK");
}
