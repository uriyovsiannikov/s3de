#include "internal.h"
#include <float.h>

static bool slabs(Aabb box,Vec3 origin,Vec3 dir,float limit,bool moving,RayHit *hit) {
    float enter=-FLT_MAX,exit=FLT_MAX;
    Vec3 normal={0};
    for(unsigned axis=0;axis<3;axis++) {
        float lo=component(box.min,axis),hi=component(box.max,axis);
        float x=component(origin,axis),v=component(dir,axis);
        if(v==0) {
            if(x<lo || x>hi || (moving && (x==lo || x==hi))) return false;
            continue;
        }
        float near_t=((v>0?lo:hi)-x)/v,far_t=((v>0?hi:lo)-x)/v;
        if(near_t>enter) {
            enter=near_t;
            normal=axis_vector(axis,v>0?-1:1);
        }
        exit=fminf(exit,far_t);
        if(exit<enter || exit<0 || enter>limit) return false;
    }
    if(moving && (enter<0 || exit<=enter)) return false;
    hit->distance=fmaxf(0,enter);
    hit->normal=enter<0?(Vec3){0}:normal;
    return true;
}
bool sweep(const Physics *p,Vec3 origin,Vec3 half,Vec3 dir,float limit,unsigned skip,RayHit *hit) {
    if(!p->count) return false;
    unsigned stack[16]={1},depth=1;
    bool found=false,moving=half.x>0;
    while(depth) {
        const Node *node=&p->nodes[stack[--depth]];
        RayHit candidate={.entity=node->entity};
        if(!slabs(expand_bounds(node->bounds,half),origin,dir,limit,
                  moving && !node->left,&candidate)) continue;
        if(node->left) {
            stack[depth++]=node->right;
            stack[depth++]=node->left;
            continue;
        }
        unsigned id=node->entity.id;
        if(id==skip || !alive(p->world,node->entity) || !(p->world->mask[id]&COLLIDER)) continue;
        if(found && candidate.distance==limit && id>hit->entity.id) continue;
        limit=candidate.distance;
        *hit=candidate;
        found=true;
    }
    if(found) hit->point=vadd(origin,vscale(dir,limit));
    return found;
}
bool raycast(const Physics *p,Vec3 origin,Vec3 direction,float distance,RayHit *hit) {
    float norm=dot3(direction,direction);
    if(!p || !hit || !finite3(origin) || !isfinite(norm) || norm<=0 ||
       !isfinite(distance) || distance<0) return false;
    return sweep(p,origin,(Vec3){0},unit3(direction),distance,UINT32_MAX,hit);
}
