#include "s3de.h"
#undef NDEBUG
#include <assert.h>

void test_character(Physics *p,World *w) {
    world_reset(w);
    Entity floor=spawn(w,(Vec3){0,-1,0}),wall=spawn(w,(Vec3){2,2,0});
    w->mask[floor.id]|=COLLIDER;
    w->body[floor.id].half=(Vec3){20,1,20};
    w->mask[wall.id]|=COLLIDER;
    w->body[wall.id].half=(Vec3){.05f,2,20};
    assert(physics_sync(p));
    Character c={.center={0,5,0},.half={.3f,.9f,.3f}};
    Vec3 still={0};
    for(int i=0;i<180;i++) assert(character_step(p,&c,still,0,15));
    assert(c.grounded && fabsf(c.center.y-.9f)<.001f);
    assert(character_step(p,&c,still,6,15) && !c.grounded);
    assert(character_step(p,&c,still,9,15) && c.velocity.y<6);
    for(int i=0;i<150;i++) assert(character_step(p,&c,(Vec3){6,0,3},0,15));
    assert(c.grounded && fabsf(c.center.x-1.65f)<.001f && c.center.z>3.7f);
    c.center.x=1.9f;
    assert(character_step(p,&c,still,0,15) && c.center.x<1.66f);
}
