#include "s3de/physics.h"
#include "../src/physics/pairs.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

typedef struct { RigidBody *b; unsigned hits; } Check;
static void check(RigidBody *x,RigidBody *y,void *context) {
    Check *c=context;
    assert(x==c->b+2 && y==c->b+130);
    c->hits++;
}
void test_pairs(void) {
    Bounds8 boxes={0};
    Vectors8 speed={0};
    float lo[]={-1,-1,-1},hi[]={1,1,1};
    for(unsigned n=0;n<1024;n++) {
        for(unsigned i=0;i<8;i++) for(unsigned a=0;a<3;a++) {
            float x=3*sinf(n*.1f+i*2+a);
            boxes.lo[a][i]=x-.25f;
            boxes.hi[a][i]=x+.25f;
            speed.component[a][i]=-x*.9f;
        }
        float dt=(n%21)*.05f;
        assert(swept_mask8(&boxes,&speed,dt,lo,hi,S3_AVX2)==
               swept_mask8(&boxes,&speed,dt,lo,hi,S3_SSE2));
    }
    RigidBody b[131];
    for(unsigned i=0;i<131;i++) {
        Convex s={.type=SHAPE_SPHERE,.rotation.w=1,.radius=.5f,.center={3*i,0,0}};
        assert(rigid_init(b+i,s,i==2?1:0,(PhysicalMaterial){0}));
    }
    b[130].shape.center=(Vec3){6,0,4};
    b[2].velocity.z=720;
    RigidScene scene={.bodies=b,.count=131,.continuous=true};
    Check c={.b=b};
    rigid_pairs(&scene,0,check,&c);
    assert(!c.hits);
    rigid_pairs(&scene,PHYSICS_DT,check,&c);
    assert(c.hits==1);
    assert(rigid_step(&scene,NULL,PHYSICS_DT) && fabsf(b[2].shape.center.z-3)<.001f);
    printf("Swept bounds, partial tiles and CCD OK (%s)\n",simd_path()==S3_AVX2?"AVX2":"SSE2");
}
