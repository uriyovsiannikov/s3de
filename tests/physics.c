#include "s3de.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

void test_character(Physics *,World *);

static Entity body(World *w,float z,float extent) {
    Entity e=spawn(w,(Vec3){0,0,z});
    w->mask[e.id]|=COLLIDER;
    w->body[e.id].half.z=extent;
    return e;
}
void test_physics(World *w) {
    Arena temp;
    assert(arena_init(&temp,512*1024));
    Physics *p=physics_create(&temp,w);
    RayHit hit;
    Vec3 origin={0},dir={0,0,9};
    assert(p && !raycast(p,origin,dir,10,&hit));
    for(unsigned i=0;i<CAPACITY;i++) body(w,(CAPACITY-i)*3.f,1);
    assert(physics_sync(p));
    assert(!raycast(p,origin,dir,1.99f,&hit));
    assert(raycast(p,origin,dir,2,&hit));
    assert(hit.entity.id==CAPACITY-1 && hit.point.z==2 && hit.normal.z==-1);
    despawn(w,hit.entity);
    assert(raycast(p,origin,dir,10,&hit) && hit.distance==5);
    assert(!raycast(p,(Vec3){2,0,0},dir,20000,&hit));
    assert(!raycast(p,origin,origin,20000,&hit));
    assert(raycast(p,(Vec3){0,0,6},dir,10,&hit) && hit.distance==0);

    world_reset(w);
    body(w,3,.01f);
    Entity e=body(w,0,.2f);
    Body *b=&w->body[e.id];
    b->velocity.z=1200;
    b->inverse_mass=1;
    b->restitution=.5f;
    assert(physics_sync(p));
    physics_step(p,origin);
    assert(w->local[e.id].position.z<2.8f && b->velocity.z==-600);
    assert(raycast(p,origin,(Vec3){0,0,-1},10,&hit) && hit.entity.id==e.id);

    world_reset(w);
    Entity a=body(w,0,.5f),other=body(w,1.2f,.5f);
    w->body[a.id].inverse_mass=w->body[other.id].inverse_mass=1;
    w->body[a.id].velocity.z=60;
    w->body[a.id].restitution=1;
    assert(physics_sync(p));
    physics_step(p,origin);
    assert(w->body[a.id].velocity.z==0 && w->body[other.id].velocity.z==60);
    despawn(w,other);
    Entity recycled=body(w,100,1);
    w->body[recycled.id].inverse_mass=1;
    physics_step(p,(Vec3){0,-12,0});
    assert(w->body[recycled.id].velocity.y==0);
    test_character(p,w);
    arena_free(&temp);
    world_reset(w);
    puts("BVH, raycasts, impacts and character OK");
}
