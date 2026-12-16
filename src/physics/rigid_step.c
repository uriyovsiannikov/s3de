#include "rigid.h"

typedef struct { RigidScene *scene; float dt; } Step;
static void integrate(void *context,unsigned i) {
    Step *step=context;
    RigidBody *b=step->scene->bodies+i;
    if(!b->inverse_mass) return;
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
    if(b->inverse_mass) terrain_contact(b,s->height,s->height_context,s->ground);
}
static void joints(RigidScene *s,float dt,bool springs) {
    for(unsigned i=0;i<s->joint_count;i++)
        if((s->joints[i].type==JOINT_SPRING)==springs) solve_joint(s->bodies,s->joints+i,dt);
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
        for(unsigned i=0;i<s->count;i++) for(unsigned j=i+1;j<s->count;j++) {
            RigidBody *a=s->bodies+i,*b=s->bodies+j;
            if(!a->inverse_mass && !b->inverse_mass) continue;
            Contact c;
            if(convex_contact(&a->shape,&b->shape,&c)) resolve_contact(a,b,c);
        }
        joints(s,dt,false);
    }
    return true;
}
