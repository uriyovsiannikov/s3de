#include "model.h"
#include "s3de/animation.h"

static Vec3 difference(Vec3 a,Vec3 b) { return vadd(a,vscale(b,-1)); }
static Vec3 local_direction(Affine parent,Vec3 d) {
    Vec3 x=cross3(parent.y,parent.z),y=cross3(parent.z,parent.x),z=cross3(parent.x,parent.y);
    return unit3((Vec3){dot3(d,x),dot3(d,y),dot3(d,z)});
}
bool animation_ik(AnimatedModel *m,unsigned tip,unsigned chain,Vec3 target,unsigned iterations,float tolerance) {
    if(!m || tip>=m->node_count || !finite3(target) || !(tolerance>=0) || !isfinite(tolerance))
        return false;
    Node *end=m->nodes+tip;
    for(unsigned pass=0;pass<iterations;pass++) {
        unsigned index=end->parent;
        for(unsigned i=0;i<chain && index!=UINT32_MAX;i++) {
            Node *joint=m->nodes+index;
            index=joint->parent;
            if(joint->fixed) continue;
            Vec3 error=difference(target,end->world.position);
            if(dot3(error,error)<=tolerance*tolerance) return true;
            Vec3 a=difference(end->world.position,joint->world.position);
            Vec3 b=difference(target,joint->world.position);
            if(index!=UINT32_MAX) {
                Affine parent=m->nodes[index].world;
                a=local_direction(parent,a);
                b=local_direction(parent,b);
            } else { a=unit3(a); b=unit3(b); }
            if(!dot3(a,a) || !dot3(b,b)) continue;
            Vec3 axis=cross3(a,b);
            float cosine=fmaxf(-1,fminf(1,dot3(a,b)));
            if(dot3(axis,axis)<1e-14f)
                axis=cross3(a,fabsf(a.x)<.8f?(Vec3){1,0,0}:(Vec3){0,1,0});
            joint->local.rotation=compose(axis_angle(axis,acosf(cosine)),joint->local.rotation);
            if(!pose_world(m)) return false;
        }
    }
    Vec3 error=difference(target,end->world.position);
    return dot3(error,error)<=tolerance*tolerance;
}
