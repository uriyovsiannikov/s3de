#include "effects.h"
static float flat(float x,float z,void *ctx) {
    (void)x; (void)z; (void)ctx;
    return 0;
}
void test_mechanics(void) {
    RigidBody b[2],pieces[8];
    Convex box={.type=SHAPE_BOX,.half={1,1,1},.rotation.w=1};
    assert(rigid_init(b,box,8,(PhysicalMaterial){0}));
    box.center.x=1.8f;
    assert(rigid_init(b+1,box,0,(PhysicalMaterial){0}));
    Contact c[4];
    assert(convex_manifold(&b->shape,&box,c)==4);
    b->mask=2;
    RigidScene scene={.bodies=b,.count=2};
    for(int i=0;i<80;i++) assert(rigid_step(&scene,NULL,PHYSICS_DT));
    assert(b->sleeping && b->shape.center.x==0);
    rigid_impulse(b,(Vec3){0},(Vec3){1,0,0});
    assert(!b->sleeping);
    b->mask=1;
    assert(rigid_step(&scene,NULL,PHYSICS_DT) && b->shape.center.x<-.1f);
    assert(!fracture_box(b,1,2,pieces) && fracture_box(b,4,2,pieces));
    assert(pieces[0].inverse_mass==1 && pieces[0].velocity.x<pieces[1].velocity.x);
    assert(buoyancy_step(b,2,2,10,0,.01f) && b->velocity.y>.19f);
    Wheel wheel={.mount={0,.5f,0},.radius=.3f,.travel=.5f,.spring=100,.grip=1,.drive=5};
    assert(wheel_step(b,wheel,flat,NULL,.01f) && b->velocity.z>0);
    Arena a;
    assert(arena_init(&a,65536));
    SoftBody *cloth=soft_create(&a,(Vec3){0,4,0},4,4,1,1);
    SoftBody *solid=soft_create(&a,(Vec3){0,1,0},2,2,2,1);
    assert(cloth && solid && solid->link_count==28);
    cloth->points[0].weight=0;
    cloth->points[1].point.x=6;
    assert(soft_step(cloth,(Vec3){0,-10,0},.01f,2,flat,NULL));
    assert(cloth->points[0].point.y==4 && cloth->links[0].torn);
    assert(soft_step(solid,(Vec3){0,-10,0},.01f,0,flat,NULL) && solid->points[7].point.y>=0);
    arena_free(&a);
    puts("Soft lattice, tearing, vehicles, buoyancy, fracture and sleeping OK");
}
