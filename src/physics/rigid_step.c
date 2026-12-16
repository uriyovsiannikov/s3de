#include "pairs.h"

typedef struct { RigidScene *scene; float dt; } Step;
static void integrate(void *context,unsigned i) {
    Step *step=context;
    RigidBody *b=step->scene->bodies+i;
    if(!b->inverse_mass) return;
    if(b->sleeping) {
        if(!len2(b->velocity) && !len2(b->angular_velocity)) return;
        rigid_wake(b);
    }
    b->velocity=vadd(b->velocity,vscale(step->scene->gravity,step->dt));
    Vec3 spin=b->angular_velocity;
    Quat delta=axis_angle(spin,sqrtf(len2(spin))*step->dt);
    Quat q=compose(delta,b->shape.rotation);
    float k=1/sqrtf(len2(q.v)+q.w*q.w);
    b->shape.rotation=(Quat){vscale(q.v,k),q.w*k};
}
static void ground(void *context,unsigned i) {
    RigidScene *s=context;
    RigidBody *b=s->bodies+i;
    if(b->inverse_mass && !b->sleeping) terrain_contact(b,s->height,s->height_context,s->ground);
}
static void joints(RigidScene *s,float dt,bool springs) {
    for(unsigned i=0;i<s->joint_count;i++)
        if((s->joints[i].type==JOINT_SPRING)==springs) solve_joint(s->bodies,s->joints+i,dt);
}
static void collide(RigidBody *a,RigidBody *b,void *context) {
    (void)context;
    Contact contacts[4];
    unsigned n=convex_manifold(&a->shape,&b->shape,contacts);
    for(unsigned i=0;i<n;i++) {
        contacts[i].depth/=n;
        resolve_contact(a,b,contacts[i]);
    }
}
bool rigid_step(RigidScene *s,Jobs *jobs,float dt) {
    if(!s || !s->bodies || (s->joint_count && !s->joints) ||
       !(dt>0 && dt<=.1f) || !finite3(s->gravity)) return false;
    for(unsigned i=0;i<s->joint_count;i++) {
        RigidJoint *j=s->joints+i;
        if(j->a>=s->count || j->b>=s->count || j->a==j->b) return false;
    }
    Step step={s,dt};
    jobs_run(jobs,integrate,&step,s->count);
    joints(s,dt,true);
    joints(s,dt,false);
    rigid_move(s,dt);
    for(unsigned pass=0;pass<5;pass++) {
        if(s->height) jobs_run(jobs,ground,s,s->count);
        rigid_pairs(s,0,collide,NULL);
        joints(s,dt,false);
    }
    for(unsigned i=0;i<s->count;i++) {
        RigidBody *b=s->bodies+i;
        if(!b->inverse_mass || b->sleeping) continue;
        if(len2(b->velocity)+len2(b->angular_velocity)>.0004f) b->idle=0;
        else if((b->idle+=dt)>=.5f) {
            b->sleeping=true;
            b->velocity=b->angular_velocity=(Vec3){0};
        }
    }
    return true;
}
