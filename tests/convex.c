#include "../src/physics/convex.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

static void reference_pairs(void) {
    Contact c;
    Convex a={.type=SHAPE_SPHERE,.rotation.w=1,.radius=.75f,.half={1,1,1}};
    Convex b=a;
    for(unsigned i=0;i<512;i++) {
        float t=i*.087f;
        b.center=(Vec3){1.64f*sinf(t),1.24f*cosf(t*1.63f),.8f*sinf(t*3.1f)};
        float length=sqrtf(dot3(b.center,b.center));
        a.type=b.type=SHAPE_SPHERE;
        Support simplex[4];
        Vec3 axis;
        assert(gjk(&a,&b,simplex,&axis)==(length<1.5f));
        bool contact=convex_contact(&a,&b,&c);
        if(contact!=(length<1.5f)) fprintf(stderr,"Sphere case %u distance %g\n",i,length);
        assert(contact==(length<1.5f));
        if(length<1.5f && length>.4f) assert(fabsf(c.depth-(1.5f-length))<.003f);
        b.type=SHAPE_CAPSULE;
        b.half.y=0;
        assert(convex_contact(&a,&b,&c)==(length<1.5f));
        if(length<1.5f && length>.4f) assert(fabsf(c.depth-(1.5f-length))<.003f);
        b.half.y=1;
        a.type=b.type=SHAPE_BOX;
        b.center=vscale(b.center,1.56f);
        bool overlap=fabsf(b.center.x)<2 && fabsf(b.center.y)<2 && fabsf(b.center.z)<2;
        assert(convex_contact(&a,&b,&c)==overlap);
    }
}
void test_convex(void) {
    reference_pairs();
    Convex a={.type=SHAPE_SPHERE,.rotation.w=1,.radius=1};
    Convex b=a;
    Contact hit;
    b.center.x=1.5f;
    assert(convex_contact(&a,&b,&hit));
    assert(fabsf(hit.depth-.5f)<.001f && hit.normal.x>.999f && fabsf(hit.point.x-.75f)<.001f);
    assert(convex_contact(&b,&a,&hit) && hit.normal.x<-.999f);
    b.center.x=2.1f;
    assert(!convex_contact(&a,&b,&hit));
    b.type=SHAPE_BOX;
    b.half=(Vec3){1,1,1};
    b.rotation=axis_angle((Vec3){0,1,0},.78539816f);
    assert(convex_contact(&a,&b,&hit) && fabsf(hit.depth-.314214f)<.002f);
    a.type=SHAPE_CAPSULE;
    a.half.y=2;
    a.center.y=2;
    assert(convex_contact(&a,&b,&hit));
    Vec3 points[8];
    for(unsigned i=0;i<8;i++) points[i]=(Vec3){i&1?1:-1,i&2?1:-1,i&4?1:-1};
    b.type=SHAPE_HULL;
    b.points=points;
    b.count=8;
    assert(convex_contact(&a,&b,&hit) && fabsf(hit.depth-.314214f)<.002f);
    b.rotation=(Quat){.w=1};
    b.center.x=50;
    float t;
    assert(convex_sweep(&a,&b,(Vec3){100,0,0},&t,&hit));
    assert(fabsf(t-.48f)<.001f && hit.normal.x>.99f);
    assert(!convex_sweep(&a,&b,(Vec3){-100,0,0},&t,&hit));
    a.center.y=9;
    assert(!convex_sweep(&a,&b,(Vec3){100,0,0},&t,&hit));
    puts("Convex GJK, EPA and continuous sweeps OK");
}
