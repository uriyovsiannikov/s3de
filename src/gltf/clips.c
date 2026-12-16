#include "animation.h"

static bool channel(Arena *a,Document *d,AnimatedModel *m,Json *samplers,Json *j,Track *t) {
    Json *target=field(j,"target"),*path=field(target,"path");
    t->node=prop(target,"node",UINT32_MAX);
    if(t->node>=m->node_count || m->nodes[t->node].fixed) return false;
    if(matches(path,"rotation")) t->path=ROTATION;
    else if(matches(path,"translation")) t->path=TRANSLATION;
    else if(matches(path,"scale")) t->path=SCALE;
    else return false;
    Json *s=element(samplers,prop(j,"sampler",UINT32_MAX));
    Json *mode=field(s,"interpolation");
    if(!mode || matches(mode,"LINEAR")) t->mode=LINEAR_KEYS;
    else if(matches(mode,"STEP")) t->mode=STEP_KEYS;
    else if(matches(mode,"CUBICSPLINE")) t->mode=CUBIC_KEYS;
    else return false;
    unsigned width=t->path==ROTATION?4:3;
    Access in,out;
    bool cubic=t->mode==CUBIC_KEYS;
    if(!accessor(d,field(s,"input"),KEY_TIME,&in) ||
       !accessor(d,field(s,"output"),width,&out) ||
       out.count!=(uint64_t)in.count*(cubic?3:1)) return false;
    t->count=in.count;
    t->times=TAKE(a,float,in.count);
    t->values=TAKE(a,Quat,out.count);
    if(!t->times || !t->values) return false;
    for(unsigned i=0;i<in.count;i++) {
        float time;
        memcpy(&time,in.p+i*in.stride,4);
        if(!isfinite(time) || time<0 || (i && time<=t->times[i-1])) return false;
        t->times[i]=time;
    }
    for(unsigned i=0;i<out.count;i++) {
        Quat q={0};
        memcpy(&q,out.p+i*out.stride,width*4);
        if(!finite3(q.v) || !isfinite(q.w)) return false;
        if(t->path==ROTATION) {
            q.v.x=-q.v.x; q.v.y=-q.v.y;
            if((!cubic || i%3==1) && fabsf(dot3(q.v,q.v)+q.w*q.w-1)>.002f) return false;
        } else if(t->path==TRANSLATION) q.v.z=-q.v.z;
        t->values[i]=q;
    }
    return true;
}
bool import_clips(Arena *a,Document *d,AnimatedModel *m) {
    Json *list=field(d->root,"animations");
    m->clip_count=length_of(list);
    m->clips=TAKE(a,Clip,m->clip_count);
    unsigned char *seen=TAKE(a,unsigned char,m->node_count);
    if(!m->clips || !seen || !m->clip_count) return false;
    Json *j=first(list);
    for(unsigned i=0;i<m->clip_count;i++,j=j->next) {
        memset(seen,0,m->node_count);
        Json *channels=field(j,"channels"),*samplers=field(j,"samplers");
        Clip *clip=m->clips+i;
        *clip=(Clip){.count=length_of(channels)};
        clip->tracks=TAKE(a,Track,clip->count);
        if(!clip->count || !clip->tracks) return false;
        Json *c=first(channels);
        for(unsigned k=0;k<clip->count;k++,c=c->next) {
            Track *t=clip->tracks+k;
            if(!channel(a,d,m,samplers,c,t) || (seen[t->node]&(1<<t->path))) return false;
            seen[t->node]|=1<<t->path;
            clip->duration=fmaxf(clip->duration,t->times[t->count-1]);
        }
    }
    return true;
}
