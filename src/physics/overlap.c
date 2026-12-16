#include "internal.h"
#include <float.h>

static bool inside(Aabb b,Vec3 pos) {
    return pos.x>b.min.x && pos.x<b.max.x && pos.y>b.min.y &&
           pos.y<b.max.y && pos.z>b.min.z && pos.z<b.max.z;
}
bool penetration(const Physics *p,Vec3 center,Vec3 half,unsigned skip,RayHit *hit) {
    if(!p->count) return false;
    unsigned stack[16]={1},depth=1;
    float deepest=0;
    while(depth) {
        const Node *node=&p->nodes[stack[--depth]];
        Aabb b=expand_bounds(node->bounds,half);
        if(!inside(b,center)) continue;
        if(node->left) {
            stack[depth++]=node->left;
            stack[depth++]=node->right;
            continue;
        }
        unsigned id=node->entity.id;
        if(id==skip || !alive(p->world,node->entity) || !(p->world->mask[id]&COLLIDER)) continue;
        float best=FLT_MAX;
        Vec3 normal={0};
        for(unsigned axis=0;axis<3;axis++) {
            float x=component(center,axis);
            float a=x-component(b.min,axis),z=component(b.max,axis)-x;
            if(fminf(a,z)<best) {
                best=fminf(a,z);
                normal=axis_vector(axis,a<z?-1:1);
            }
        }
        if(best>deepest) {
            deepest=best;
            *hit=(RayHit){node->entity,center,normal,best};
        }
    }
    return deepest>0;
}
