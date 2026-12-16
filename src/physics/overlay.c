#include "internal.h"
#include "s3de/debug.h"

bool debug_box(Renderer *r,Aabb bounds,Vec3 color) {
    Vec3 a=bounds.min,b=bounds.max;
    Vec3 v[8];
    for(unsigned i=0;i<8;i++) v[i]=(Vec3){i&1?b.x:a.x,i&2?b.y:a.y,i&4?b.z:a.z};
    for(unsigned bit=1;bit<8;bit*=2)
        for(unsigned i=0;i<8;i++)
            if(!(i&bit) && !debug_line(r,v[i],v[i|bit],color)) return false;
    return true;
}
unsigned debug_physics(Renderer *r,const Physics *p,bool colliders,bool tree) {
    unsigned count=0;
    for(unsigned i=1;i<=p->used;i++) {
        const Node *node=&p->nodes[i];
        if(node->left?!tree:!colliders) continue;
        Vec3 color=node->left?(Vec3){1,.55f,.08f}:(Vec3){.05f,1,.65f};
        if(!debug_box(r,node->bounds,color)) break;
        count++;
    }
    return count;
}
