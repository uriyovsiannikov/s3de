#include "s3de/ai.h"

static BehaviorStatus tick(const Behavior *b,void *ctx,float dt,unsigned depth) {
    if(!b || !depth) return AI_FAILURE;
    if(b->kind==AI_LEAF) return b->action?b->action(ctx,dt):AI_FAILURE;
    if(!b->children) return AI_FAILURE;
    BehaviorStatus proceed=b->kind==AI_SELECTOR?AI_FAILURE:AI_SUCCESS;
    for(unsigned i=0;i<b->count;i++) {
        BehaviorStatus result=tick(b->children+i,ctx,dt,depth-1);
        if(result!=proceed) return result;
    }
    return proceed;
}
BehaviorStatus behavior_tick(const Behavior *b,void *ctx,float dt) {
    return dt>=0 && isfinite(dt)?tick(b,ctx,dt,64):AI_FAILURE;
}
unsigned perceive(Perception p,Vec3 target,float loudness,const Physics *world) {
    Vec3 d=vadd(target,vscale(p.position,-1));
    float distance=sqrtf(dot3(d,d));
    Vec3 n=unit3(d);
    RayHit hit;
    bool blocked=world && distance>.01f && raycast(world,p.position,n,distance-.01f,&hit);
    unsigned flags=0;
    if(!blocked && distance<=p.range && dot3(n,unit3(p.forward))>=p.cosine) flags|=SENSE_VISIBLE;
    if(loudness>0 && distance<=p.hearing*loudness*(blocked?.4f:1)) flags|=SENSE_HEARD;
    return flags;
}
