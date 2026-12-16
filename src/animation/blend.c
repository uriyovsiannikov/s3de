#include "model.h"
#include "s3de/motion.h"

static Vec3 mix(Vec3 a,Vec3 b,float t) {
    return vadd(vscale(a,1-t),vscale(b,t));
}
Transform pose_mix(Transform a,Transform b,float t) {
    Quat x=a.rotation,y=b.rotation;
    float sign=dot3(x.v,y.v)+x.w*y.w<0?-1:1;
    Quat q={mix(x.v,vscale(y.v,sign),t),x.w*(1-t)+y.w*sign*t};
    float inv=1/sqrtf(dot3(q.v,q.v)+q.w*q.w);
    return (Transform){mix(a.position,b.position,t),{vscale(q.v,inv),q.w*inv},mix(a.scale,b.scale,t)};
}
static Transform sample_node(const AnimatedModel *m,const Clip *clip,float phase,unsigned index,Vec3 *motion) {
    Transform out=m->nodes[index].rest;
    float cycles=floorf(phase);
    for(unsigned i=0;i<clip->count;i++) {
        const Track *track=clip->tracks+i;
        if(track->node!=index) continue;
        Quat q=sample_track(track,(phase-cycles)*clip->duration);
        if(track->path==ROTATION) out.rotation=q;
        else if(track->path==SCALE) out.scale=q.v;
        else if(!motion) out.position=q.v;
        else {
            Vec3 start=sample_track(track,0).v,end=sample_track(track,clip->duration).v;
            *motion=vadd(q.v,vadd(vscale(end,cycles),vscale(start,-1-cycles)));
        }
    }
    return out;
}
bool animation_blend(AnimatedModel *m,BlendTree tree,float phase,unsigned root,Vec3 *motion) {
    if(!m || !isfinite(phase) || !tree.nodes || !tree.count || tree.count>64 ||
       (root!=UINT32_MAX && root>=m->node_count)) return false;
    Transform pose[64];
    Vec3 displacement[64]={0};
    for(unsigned i=0;i<m->node_count;i++) {
        for(unsigned j=0;j<tree.count;j++) {
            BlendNode n=tree.nodes[j];
            if(n.branch) {
                if(n.a>=j || n.b>=j || !(n.weight>=0 && n.weight<=1)) return false;
                pose[j]=pose_mix(pose[n.a],pose[n.b],n.weight);
                if(i==root) displacement[j]=mix(displacement[n.a],displacement[n.b],n.weight);
            } else {
                if(n.clip>=m->clip_count) return false;
                pose[j]=sample_node(m,m->clips+n.clip,phase,i,i==root?displacement+j:NULL);
            }
        }
        m->nodes[i].local=pose[tree.count-1];
    }
    if(motion) *motion=displacement[tree.count-1];
    return pose_world(m);
}
