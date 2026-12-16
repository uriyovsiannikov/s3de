#include "convex.h"

bool convex_valid(const Convex *s) {
    if(!s || !finite3(s->center)) return false;
    float norm=len2(s->rotation.v)+s->rotation.w*s->rotation.w;
    if(!(fabsf(norm-1)<.0001f)) return false;
    switch(s->type) {
    case SHAPE_HULL:
        if(!s->points || s->count<4) return false;
        for(unsigned i=0;i<s->count;i++) if(!finite3(s->points[i])) return false;
        return true;
    case SHAPE_BOX:
        return finite3(s->half) && s->half.x>0 && s->half.y>0 && s->half.z>0;
    case SHAPE_CAPSULE:
        if(!isfinite(s->half.y) || s->half.y<0) return false;
        return s->radius>0 && isfinite(s->radius);
    case SHAPE_SPHERE:
        return s->radius>0 && isfinite(s->radius);
    }
    return false;
}
static float side(float half,float d) { return d>0?half:d<0?-half:0; }
Vec3 convex_support(const Convex *s,Vec3 direction) {
    Vec3 d=unrotate(s->rotation,direction),p;
    if(s->type==SHAPE_HULL) {
        p=s->points[0];
        for(unsigned i=1;i<s->count;i++)
            if(dot3(s->points[i],d)>dot3(p,d)) p=s->points[i];
    } else if(s->type==SHAPE_BOX) {
        p=(Vec3){side(s->half.x,d.x),side(s->half.y,d.y),side(s->half.z,d.z)};
    } else {
        p=vscale(unit3(d),s->radius);
        if(s->type==SHAPE_CAPSULE) p.y+=side(s->half.y,d.y);
    }
    return vadd(s->center,rotate3(s->rotation,p));
}
