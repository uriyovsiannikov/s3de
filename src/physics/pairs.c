#include "pairs.h"

// Bounds are rebuilt for each solver pass. Use the same support mapping as GJK.
static void bounds(const RigidBody *b,float dt,float lo[3],float hi[3]) {
    const Vec3 axes[]={{1,0,0},{0,1,0},{0,0,1}};
    for(unsigned a=0;a<3;a++) {
        Vec3 n=axes[a];
        float delta=dot3(n,b->velocity)*dt;
        lo[a]=dot3(n,convex_support(&b->shape,neg(n)))+fminf(0,delta)-.0001f;
        hi[a]=dot3(n,convex_support(&b->shape,n))+fmaxf(0,delta)+.0001f;
    }
}
enum { BLOCK=128 };
static void pack(const RigidBody *b,unsigned n,Bounds8 *boxes,Vectors8 *speed) {
    for(unsigned i=0;i<n;i++) {
        float lo[3],hi[3];
        bounds(b+i,0,lo,hi);
        Vec3 v=b[i].velocity;
        unsigned k=i/8,lane=i%8;
        speed[k].component[0][lane]=v.x;
        speed[k].component[1][lane]=v.y;
        speed[k].component[2][lane]=v.z;
        for(unsigned a=0;a<3;a++) {
            boxes[k].lo[a][lane]=lo[a];
            boxes[k].hi[a][lane]=hi[a];
        }
    }
}
static bool enabled(const RigidBody *a,const RigidBody *b) {
    return (a->mask&b->layer) && (b->mask&a->layer) &&
        ((a->inverse_mass && !a->sleeping) || (b->inverse_mass && !b->sleeping));
}
void rigid_pairs(RigidScene *scene,float dt,PairFn visit,void *context) {
    RigidBody *b=scene->bodies;
    if(scene->count<16) {
        for(unsigned i=0;i<scene->count;i++) for(unsigned j=i+1;j<scene->count;j++)
            if(enabled(b+i,b+j)) visit(b+i,b+j,context);
        return;
    }
    SimdPath mode=simd_path();
    Bounds8 boxes[BLOCK/8]={0};
    Vectors8 speed[BLOCK/8]={0};
    for(unsigned base=0;base<scene->count;) {
        unsigned n=scene->count-base;
        if(n>BLOCK) n=BLOCK;
        pack(b+base,n,boxes,speed);
        for(unsigned i=0;i<base+n-1;i++) {
            float lo[3],hi[3];
            bounds(b+i,dt,lo,hi);
            unsigned begin=i<base?0:i+1-base;
            for(unsigned k=begin/8;k<(n+7)/8;k++) {
                unsigned mask=swept_mask8(boxes+k,speed+k,dt,lo,hi,mode);
                while(mask) {
                    unsigned j=k*8+__builtin_ctz(mask);
                    mask&=mask-1;
                    if(j>=begin && j<n && enabled(b+i,b+base+j))
                        visit(b+i,b+base+j,context);
                }
            }
        }
        base+=n;
    }
}
