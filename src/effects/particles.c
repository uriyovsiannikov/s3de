#include "pool.h"
#include "s3de/transform.h"

Particles *particles_create(Arena *a,unsigned n,unsigned seed) {
    if(!a || !n || n>1048576) return NULL;
    size_t mark=a->used;
    Particles *p=TAKE(a,Particles,1);
    if(!p) return NULL;
    *p=(Particles){.capacity=n,.seed=seed};
    p->sparks=TAKE(a,Spark,n);
    p->motion=TAKE(a,Motion,n);
    if(p->sparks && p->motion) return p;
    a->used=mark;
    return NULL;
}
unsigned particles_count(const Particles *p) { return p?p->count:0; }
void particles_clear(Particles *p) { if(p) p->count=0; }

static float random_axis(Particles *p) {
    p->seed=p->seed*1664525u+1013904223u;
    return (p->seed>>8)*(2.f/16777216)-1;
}
unsigned particles_burst(Particles *p,const Emitter *e,unsigned count) {
    if(!p || !e || !finite3(e->position) || !finite3(e->velocity) || !finite3(e->color) ||
       !(e->radius>0 && e->lifetime>0 && e->spread>=0) ||
       !isfinite(e->radius+e->lifetime+e->spread)) return 0;
    if(count>p->capacity-p->count) count=p->capacity-p->count;
    for(unsigned i=0;i<count;i++) {
        unsigned n=p->count++;
        Vec3 delta;
        delta.x=random_axis(p); delta.y=random_axis(p); delta.z=random_axis(p);
        p->motion[n]=(Motion){vadd(e->velocity,vscale(delta,e->spread)),0,e->lifetime};
        p->sparks[n]=(Spark){e->position,e->radius,e->color,1};
    }
    return count;
}
unsigned particles_emit(Particles *p,Emitter *e,float dt) {
    if(!e || !p || !(dt>=0 && e->rate>=0)) return 0;
    double total=e->remainder+(double)dt*e->rate;
    if(!isfinite(total) || total<0) return 0;
    e->remainder=total-floor(total);
    return particles_burst(p,e,total>=p->capacity?p->capacity:(unsigned)total);
}
void particles_step(Particles *p,float dt,Vec3 accel) {
    if(!p || !(dt>0) || !isfinite(dt) || !finite3(accel)) return;
    Vec3 dv=vscale(accel,dt);
    for(unsigned i=0;i<p->count;) {
        Motion *m=p->motion+i;
        Spark *s=p->sparks+i;
        m->age+=dt;
        if(m->age>=m->lifetime) {
            --p->count;
            *m=p->motion[p->count];
            *s=p->sparks[p->count];
            continue;
        }
        s->position=vadd(s->position,vscale(vadd(m->velocity,vscale(dv,.5f)),dt));
        m->velocity=vadd(m->velocity,dv);
        s->fade=1-m->age/m->lifetime;
        i++;
    }
}
