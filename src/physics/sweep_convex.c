#include "convex.h"

bool convex_sweep(const Convex *a,const Convex *b,Vec3 delta,float *fraction,Contact *hit) {
    if(!fraction || !hit || !finite3(delta) || !convex_valid(a) || !convex_valid(b)) return false;
    Convex moving=*a;
    float t=0;
    Vec3 last={0};
    for(unsigned i=0;i<64;i++) {
        Support simplex[4];
        Vec3 n={0};
        if(gjk(&moving,b,simplex,&n)) {
            *fraction=t;
            if(!i) return convex_contact(a,b,hit);
            *hit=(Contact){last,convex_support(&moving,last),0};
            return true;
        }
        float gap=-dot3(support(&moving,b,n).p,n);
        float speed=dot3(delta,n);
        if(speed<=0 || gap<-.0001f) return false;
        if(gap<=.00001f) {
            *hit=(Contact){n,convex_support(&moving,n),0};
            *fraction=t;
            return true;
        }
        t+=gap/speed;
        if(t>1) return false;
        last=n;
        moving.center=vadd(a->center,vscale(delta,t));
    }
    return false;
}
