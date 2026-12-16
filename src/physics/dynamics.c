#include "internal.h"

static void impulse(Body *a,Body *b,Vec3 normal) {
    Vec3 other=b->inverse_mass>0?b->velocity:(Vec3){0};
    float closing=dot3(sub3(a->velocity,other),normal);
    if(closing>=0) return;
    float bounce=closing<-.5f?fmaxf(a->restitution,b->restitution):0;
    float magnitude=-(1+bounce)*closing/(a->inverse_mass+b->inverse_mass);
    a->velocity=vadd(a->velocity,vscale(normal,magnitude*a->inverse_mass));
    if(b->inverse_mass>0)
        b->velocity=sub3(b->velocity,vscale(normal,magnitude*b->inverse_mass));
}

static void integrate(Physics *p,unsigned id) {
    World *w=p->world;
    Body *b=&w->body[id];
    Vec3 pos=w->local[id].position;
    Aabb bounds=p->nodes[p->leaf[id]].bounds;
    Vec3 half=vscale(sub3(bounds.max,bounds.min),.5f);
    RayHit hit;
    float time=PHYSICS_DT;
    for(unsigned i=0;i<MAX_CONTACTS && time>0;i++) {
        if(penetration(p,pos,half,id,&hit)) {
            pos=vadd(pos,vscale(hit.normal,hit.distance+CONTACT_GAP));
        } else {
            Vec3 delta=vscale(b->velocity,time);
            if(!sweep(p,pos,half,delta,1,id,&hit)) {
                pos=vadd(pos,delta);
                break;
            }
            pos=vadd(hit.point,vscale(hit.normal,CONTACT_GAP));
            time*=1-hit.distance;
        }
        impulse(b,&w->body[hit.entity.id],hit.normal);
    }
    w->local[id].position=w->global[id].position=pos;
    w->cached[id]=0;
    bvh_refit(p,id);
}

static bool active(const Physics *p,unsigned id) {
    const World *w=p->world;
    return (w->mask[id]&COLLIDER) && w->body[id].inverse_mass>0 &&
           alive(w,p->nodes[p->leaf[id]].entity);
}

void physics_step(Physics *p,Vec3 gravity) {
    World *w=p->world;
    Vec3 dv=vscale(gravity,PHYSICS_DT);
    for(unsigned j=0;j<p->count;j++) {
        unsigned i=p->order[j].id;
        if(active(p,i)) w->body[i].velocity=vadd(w->body[i].velocity,dv);
    }
    for(unsigned j=0;j<p->count;j++) {
        unsigned i=p->order[j].id;
        if(active(p,i)) integrate(p,i);
    }
}
