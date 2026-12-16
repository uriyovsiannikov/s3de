#include "convex.h"
static unsigned corners(const Convex *a,const Convex *b,Vec3 dir,Contact c,Contact *out) {
    Vec3 h=a->half;
    float plane=dot3(convex_support(a,dir),dir);
    unsigned count=0;
    for(unsigned i=0;i<8 && count<4;i++) {
        Vec3 local={i&1?h.x:-h.x,i&2?h.y:-h.y,i&4?h.z:-h.z};
        Vec3 p=vadd(a->center,rotate3(a->rotation,local));
        if(plane-dot3(p,dir)>.0005f) continue;
        Vec3 q=unrotate(b->rotation,diff(p,b->center));
        if(fabsf(q.x)>b->half.x+.0005f || fabsf(q.y)>b->half.y+.0005f ||
           fabsf(q.z)>b->half.z+.0005f) continue;
        out[count++]=(Contact){c.normal,diff(p,vscale(dir,.5f*c.depth)),c.depth};
    }
    return count;
}
unsigned convex_manifold(const Convex *a,const Convex *b,Contact out[4]) {
    Contact c;
    if(!out || !convex_contact(a,b,&c)) return 0;
    if(a->type==SHAPE_BOX && b->type==SHAPE_BOX) {
        unsigned n=corners(a,b,c.normal,c,out);
        if(n>=2) return n;
        n=corners(b,a,neg(c.normal),c,out);
        if(n>=2) return n;
    }
    out[0]=c;
    return 1;
}
