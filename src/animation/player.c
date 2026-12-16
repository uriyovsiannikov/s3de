#include "model.h"
#include "s3de/motion.h"

struct MotionPlayer {
    AnimatedModel *model;
    const MotionState *states;
    unsigned count,current,root;
    float phase,fade,elapsed;
    Transform *previous;
};

MotionPlayer *motion_create(Arena *a,AnimatedModel *m,const MotionState *states,unsigned count,unsigned root) {
    if(!a || !m || !states || !count) return NULL;
    for(unsigned i=0;i<count;i++) {
        MotionState s=states[i];
        if(!(s.seconds>0) || !isfinite(s.seconds) || (s.count && !s.events)) return NULL;
        float last=0;
        for(unsigned j=0;j<s.count;j++) {
            float t=s.events[j].phase;
            if(!(t>0 && t<=1 && t>=last)) return NULL;
            last=t;
        }
    }
    MotionPlayer *p=TAKE(a,MotionPlayer,1);
    Transform *pose=TAKE(a,Transform,m->node_count);
    if(!p || !pose || !animation_blend(m,states->tree,0,root,NULL)) return NULL;
    *p=(MotionPlayer){.model=m,.states=states,.count=count,.root=root,.previous=pose};
    return p;
}
bool motion_transition(MotionPlayer *p,unsigned state,float fade) {
    if(!p || state>=p->count || fade<0 || !isfinite(fade)) return false;
    if(state==p->current) return true;
    for(unsigned i=0;i<p->model->node_count;i++) p->previous[i]=p->model->nodes[i].local;
    p->current=state;
    p->phase=p->elapsed=0;
    p->fade=fade;
    return true;
}
bool motion_step(MotionPlayer *p,float dt,Vec3 *delta,MotionCallback emit,void *context) {
    if(!p || dt<0 || !isfinite(dt)) return false;
    MotionState s=p->states[p->current];
    float start=p->phase,end=start+dt/s.seconds;
    if(end>1024) return false;
    AnimatedModel *m=p->model;
    Vec3 a={0},b;
    if(p->root!=UINT32_MAX && !animation_blend(m,s.tree,start,p->root,&a)) return false;
    if(!animation_blend(m,s.tree,end,p->root,&b)) return false;
    p->elapsed+=dt;
    float weight=p->elapsed<p->fade?p->elapsed/p->fade:1;
    if(weight<1) {
        for(unsigned i=0;i<m->node_count;i++)
            m->nodes[i].local=pose_mix(p->previous[i],m->nodes[i].local,weight);
        if(!pose_world(m)) return false;
    }
    if(delta) *delta=vscale(vadd(b,vscale(a,-1)),weight);
    p->phase=end-floorf(end);
    if(emit) for(unsigned cycle=0;cycle<=end;cycle++) {
        for(unsigned i=0;i<s.count;i++) {
            float time=cycle+s.events[i].phase;
            if(time>start && time<=end) emit(context,s.events[i].id);
        }
    }
    return true;
}
