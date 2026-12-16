#include "probes.h"
#include "../physics/internal.h"
#include <string.h>
Probes *probes_create(Arena *a,ProbeGrid g) {
    if(!a || !finite3(g.origin) || !(g.step>.001f && g.step<1e6f) ||
       !g.x || !g.y || !g.z || g.x>128 || g.y>128 || g.z>128 || g.x*g.y*g.z>65536) return NULL;
    Probes *p=TAKE(a,Probes,1);
    unsigned n=g.x*g.y*g.z;
    ProbeFace *data=TAKE(a,ProbeFace,n*12);
    if(!p || !data) return NULL;
    memset(data,0,sizeof(*data)*n*12);
    *p=(Probes){g,n,data,data+6*n,false};
    return p;
}
static unsigned nearest(float x,unsigned n) {
    return (unsigned)fminf(n-1,fmaxf(0,x+.5f));
}
Vec3 probe_radiance(const Probes *p,Vec3 pos,Vec3 d) {
    if(!p || !p->ready) return (Vec3){0};
    ProbeGrid g=p->grid;
    Vec3 q=vscale(sub3(pos,g.origin),1/g.step);
    unsigned i=nearest(q.x,g.x)+g.x*(nearest(q.y,g.y)+g.y*nearest(q.z,g.z));
    Vec3 sum={0};
    d=unit3(d);
    for(unsigned a=0;a<3;a++) {
        float f=component(d,a);
        sum=vadd(sum,vscale(p->faces[6*i+2*a+(f<0)].rgb,f*f));
    }
    return sum;
}
typedef struct { Probes *p; Physics *scene; ProbeLight light; } Trace;
static Vec3 trace_hit(Trace *t,RayHit hit) {
    World *w=t->scene->world;
    unsigned id=hit.entity.id;
    Vec3 base=w->box[id].color;
    Vec3 start=vadd(hit.point,vscale(hit.normal,.002f));
    Vec3 lit=vscale(probe_radiance(t->p,start,hit.normal),.65f);
    RayHit blocker;
    float sun=dot3(t->light.sun,hit.normal);
    if(sun>0 && !raycast(t->scene,start,t->light.sun,10000,&blocker))
        lit=vadd(lit,vscale(t->light.sun_color,sun));
    for(unsigned j=0;j<w->groups.light_count && j<MAX_LIGHTS;j++) {
        unsigned k=w->groups.light_ids[j];
        Light l=w->light[k];
        Vec3 delta=sub3(w->global[k].position,start);
        float dist=sqrtf(dot3(delta,delta));
        if(dist>=l.radius || dist<.001f) continue;
        float falloff=1-dist/l.radius;
        float cosine=dot3(delta,hit.normal)/dist;
        if(cosine>0 && !raycast(t->scene,start,delta,dist,&blocker))
            lit=vadd(lit,vscale(l.color,falloff*falloff*cosine));
    }
    float e=fmaxf(0,w->material[id].emission);
    return (Vec3){base.x*(lit.x+e),base.y*(lit.y+e),base.z*(lit.z+e)};
}
static void capture(void *ctx,unsigned i) {
    Trace *t=ctx;
    Probes *p=t->p;
    ProbeGrid g=p->grid;
    Vec3 xyz={i%g.x,(i/g.x)%g.y,i/(g.x*g.y)};
    Vec3 pos=vadd(g.origin,vscale(xyz,g.step));
    for(unsigned face=0;face<6;face++) {
        unsigned axis=face/2,k=6*i+face;
        Vec3 d=axis_vector(axis,(face&1)?-1:1);
        Vec3 color={0};
        float depth=g.step*12;
        for(unsigned ray=0;ray<5;ray++) {
            Vec3 dir=d;
            if(ray) dir=vadd(dir,axis_vector((axis+1+(ray-1)/2)%3,(ray&1)?.55f:-.55f));
            RayHit hit;
            bool found=raycast(t->scene,pos,dir,g.step*12,&hit);
            if(!ray && found) depth=hit.distance;
            color=vadd(color,found?trace_hit(t,hit):t->light.sky);
        }
        float h=p->ready?t->light.history:0;
        p->next[k]=(ProbeFace){vadd(vscale(p->faces[k].rgb,h),vscale(color,.2f*(1-h))),depth};
    }
}
bool probes_step(Probes *p,Physics *scene,Jobs *jobs,ProbeLight light) {
    if(!p || !scene || !finite3(light.sky) || !finite3(light.sun) || !finite3(light.sun_color) ||
       !(light.history>=0 && light.history<1) || !physics_sync(scene)) return false;
    light.sun=unit3(light.sun);
    Trace t={p,scene,light};
    jobs_run(jobs,capture,&t,p->count);
    ProbeFace *old=p->faces;
    p->faces=p->next; p->next=old;
    p->ready=true;
    return true;
}
