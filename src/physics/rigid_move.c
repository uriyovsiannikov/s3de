#include "rigid.h"

static void advance(RigidScene *scene,float dt) {
    for(unsigned i=0;i<scene->count;i++) {
        RigidBody *b=scene->bodies+i;
        if(b->inverse_mass) b->shape.center=vadd(b->shape.center,vscale(b->velocity,dt));
    }
}
void rigid_move(RigidScene *s,float dt) {
    if(!s->continuous) { advance(s,dt); return; }
    for(unsigned pass=0;pass<16 && dt>0;pass++) {
        float first=1;
        RigidBody *a=NULL,*b=NULL;
        Contact closest={0};
        for(unsigned i=0;i<s->count;i++) for(unsigned j=i+1;j<s->count;j++) {
            RigidBody *x=s->bodies+i,*y=s->bodies+j;
            if(!x->inverse_mass && !y->inverse_mass) continue;
            Vec3 delta=vscale(diff(x->velocity,y->velocity),dt);
            if(len2(delta)<1e-12f) continue;
            float time;
            Contact c;
            if(!convex_sweep(&x->shape,&y->shape,delta,&time,&c) ||
               time>first || dot3(delta,c.normal)<=1e-7f) continue;
            first=time;
            a=x; b=y;
            closest=c;
            closest.point=vadd(c.point,vscale(y->velocity,dt*time));
        }
        advance(s,dt*first);
        if(!a) return;
        resolve_contact(a,b,closest);
        dt*=1-first;
    }
    advance(s,dt);
}
