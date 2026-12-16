#include "model.h"

static Quat add(Quat a,Quat b,float x,float y) {
    return (Quat){vadd(vscale(a.v,x),vscale(b.v,y)),a.w*x+b.w*y};
}
static Quat slerp(Quat a,Quat b,float u) {
    float dot=dot3(a.v,b.v)+a.w*b.w;
    float sign=dot<0?-1:1;
    if(fabsf(dot)>.9995f) return add(a,b,1-u,sign*u);
    float angle=acosf(fabsf(dot)),inv=1/sinf(angle);
    return add(a,b,sinf((1-u)*angle)*inv,sign*sinf(u*angle)*inv);
}
// affine_local normalizes rotations after interpolation.
Quat sample_track(const Track *t,float time) {
    unsigned lo=0,hi=t->count-1;
    bool cubic=t->mode==CUBIC_KEYS;
    const Quat *v=t->values+(cubic?1:0);
    if(time<=t->times[0]) return *v;
    if(time>=t->times[hi]) return v[hi*(cubic?3:1)];
    while(hi-lo>1) {
        unsigned mid=lo+(hi-lo)/2;
        if(t->times[mid]<=time) lo=mid;
        else hi=mid;
    }
    if(t->mode==STEP_KEYS) return v[lo];
    float span=t->times[hi]-t->times[lo];
    float u=(time-t->times[lo])/span;
    if(!cubic) return t->path==ROTATION?slerp(v[lo],v[hi],u):add(v[lo],v[hi],1-u,u);
    float s=1-u;
    Quat point=add(v[lo*3],v[hi*3],(1+2*u)*s*s,(1+2*s)*u*u);
    Quat slope=add(v[lo*3+1],v[hi*3-1],span*u*s*s,-span*u*u*s);
    return add(point,slope,1,1);
}
