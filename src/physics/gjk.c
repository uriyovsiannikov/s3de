#include "convex.h"

static Vec3 perpendicular(Vec3 v) {
    Vec3 a=fabsf(v.x)<fabsf(v.y)?(Vec3){1,0,0}:(Vec3){0,1,0};
    return cross3(v,a);
}
static unsigned line(Support *s,Vec3 *d) {
    Vec3 a=s[0].p,ab=diff(s[1].p,a);
    if(dot3(ab,a)>=0) { *d=neg(a); return 1; }
    *d=cross3(cross3(ab,neg(a)),ab);
    if(len2(*d)<=1e-12f*len2(ab)*len2(ab)*len2(a)) *d=perpendicular(ab);
    return 2;
}
static unsigned triangle(Support *s,Vec3 *d) {
    Vec3 a=s[0].p,ab=diff(s[1].p,a),ac=diff(s[2].p,a);
    Vec3 n=cross3(ab,ac);
    if(dot3(cross3(n,ac),a)<0) {
        if(dot3(ac,a)<0) s[1]=s[2];
        return line(s,d);
    }
    if(dot3(cross3(ab,n),a)<0) return line(s,d);
    if(dot3(n,a)>0) {
        Support temp=s[1]; s[1]=s[2]; s[2]=temp;
        n=neg(n);
    }
    *d=n;
    return 3;
}
static unsigned tetrahedron(Support *s,Vec3 *d) {
    Vec3 a=s[0].p;
    for(unsigned i=0;i<3;i++) {
        Support b=s[1+i],c=s[1+(i+1)%3],other=s[1+(i+2)%3];
        Vec3 n=cross3(diff(b.p,a),diff(c.p,a));
        if(dot3(n,diff(other.p,a))>0) n=neg(n);
        if(dot3(n,a)<-1e-6f*sqrtf(len2(n))) {
            s[1]=b; s[2]=c;
            return triangle(s,d);
        }
    }
    return 4;
}
bool gjk(const Convex *a,const Convex *b,Support s[4],Vec3 *axis) {
    Vec3 d=diff(b->center,a->center);
    if(len2(d)<1e-12f) d=(Vec3){1,0,0};
    unsigned n=0;
    for(unsigned i=0;i<64;i++) {
        if(len2(d)<1e-24f) return false;
        *axis=unit3(d);
        Support v=support(a,b,*axis);
        if(dot3(v.p,*axis)<=0) return false;
        for(unsigned j=n;j;j--) s[j]=s[j-1];
        s[0]=v;
        if(!n) { d=neg(v.p); n=1; }
        else if(n==1) n=line(s,&d);
        else if(n==2) n=triangle(s,&d);
        else n=tetrahedron(s,&d);
        if(n==4) return true;
    }
    return false;
}
