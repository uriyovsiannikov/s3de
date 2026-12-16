#include "pairs.h"

static void advance(RigidScene *scene,float dt) {
    for(unsigned i=0;i<scene->count;i++) {
        RigidBody *b=scene->bodies+i;
        if(b->inverse_mass) b->shape.center=vadd(b->shape.center,vscale(b->velocity,dt));
    }
}
typedef struct {
    float first,dt;
    RigidBody *a,*b;
    Contact contact;
} Impact;
static void check_impact(RigidBody *x,RigidBody *y,void *context) {
    Impact *impact=context;
    Vec3 delta=vscale(diff(x->velocity,y->velocity),impact->dt);
    if(len2(delta)<1e-12f) return;
    float time;
    Contact c;
    if(!convex_sweep(&x->shape,&y->shape,delta,&time,&c) ||
       time>impact->first || dot3(delta,c.normal)<=1e-7f) return;
    impact->first=time;
    impact->a=x;
    impact->b=y;
    c.point=vadd(c.point,vscale(y->velocity,impact->dt*time));
    impact->contact=c;
}
void rigid_move(RigidScene *s,float dt) {
    if(!s->continuous) { advance(s,dt); return; }
    for(unsigned pass=0;pass<16 && dt>0;pass++) {
        Impact impact={.first=1,.dt=dt};
        rigid_pairs(s,dt,check_impact,&impact);
        advance(s,dt*impact.first);
        if(!impact.a) return;
        resolve_contact(impact.a,impact.b,impact.contact);
        dt*=1-impact.first;
    }
    advance(s,dt);
}
