#include "rigid.h"

static void align_axes(RigidBody *a,RigidBody *b,const RigidJoint *j,float dt) {
    Vec3 axis=unit3(rotate3(a->shape.rotation,j->axis_a));
    Vec3 other=unit3(rotate3(b->shape.rotation,j->axis_b));
    Vec3 relative=diff(a->angular_velocity,b->angular_velocity);
    Vec3 twist=vscale(axis,dot3(relative,axis));
    Vec3 target=vscale(cross3(axis,other),.18f/dt);
    Vec3 error=diff(target,diff(relative,twist));
    if(len2(error)<1e-12f) return;
    Vec3 n=unit3(error);
    float k=dot3(n,vadd(inertia(a,n),inertia(b,n)));
    if(k<=0) return;
    Vec3 impulse=vscale(error,1/k);
    a->angular_velocity=vadd(a->angular_velocity,inertia(a,impulse));
    b->angular_velocity=diff(b->angular_velocity,inertia(b,impulse));
}
void solve_joint(RigidBody *bodies,const RigidJoint *j,float dt) {
    RigidBody *a=bodies+j->a,*b=bodies+j->b;
    if(a->inverse_mass+b->inverse_mass==0) return;
    Vec3 p=vadd(a->shape.center,rotate3(a->shape.rotation,j->anchor_a));
    Vec3 q=vadd(b->shape.center,rotate3(b->shape.rotation,j->anchor_b));
    Vec3 offset=diff(q,p);
    float distance=sqrtf(len2(offset));
    bool ball=j->type==JOINT_BALL || j->type==JOINT_HINGE;
    if(j->type==JOINT_HINGE) align_axes(a,b,j,dt);
    const Vec3 axes[]={{1,0,0},{0,1,0},{0,0,1}};
    for(unsigned i=0;i<(ball?3u:1u);i++) {
        Vec3 n=ball?axes[i]:distance>0?unit3(offset):axes[0];
        float error=ball?dot3(offset,n):distance-j->length;
        float velocity=dot3(diff(speed_at(b,q),speed_at(a,p)),n);
        float k=response(a,p,n)+response(b,q,n);
        float impulse=(velocity+.18f*error/dt)/k;
        if(j->type==JOINT_SPRING) {
            float damp=j->damping+j->stiffness*dt;
            impulse=dt*(j->stiffness*error+damp*velocity)/(1+dt*damp*k);
        }
        rigid_impulse(a,p,vscale(n,impulse));
        rigid_impulse(b,q,vscale(n,-impulse));
    }
}
