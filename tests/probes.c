#include "effects.h"
void test_probes(Renderer *r,World *w) {
    world_reset(w);
    Arena a;
    assert(arena_init(&a,1024*1024));
    Physics *scene=physics_create(&a,w);
    Vec3 center={0,0,3};
    Probes *p=probes_create(&a,(ProbeGrid){center,8,1,1,1});
    assert(p && scene);
    unsigned wall=block(w,(Vec3){0,0,4},(Vec3){4,4,1});
    unsigned lamp=block(w,(Vec3){0,0,-1},(Vec3){10,10,1});
    w->mask[wall]|=COLLIDER;
    w->mask[lamp]|=COLLIDER;
    w->body[wall].half=(Vec3){2,2,.5f};
    w->body[lamp].half=(Vec3){5,5,.5f};
    w->material[lamp].emission=2;
    RenderSettings settings={.exposure=1};
    unsigned dark=red_pixel(r,w,(Camera){0},settings);
    ProbeLight light={0};
    assert(probes_step(p,scene,NULL,light));
    Vec3 front={0,0,1},back={0,0,-1};
    assert(probe_radiance(p,center,front).x==0 && probe_radiance(p,center,back).x>1);
    assert(probes_step(p,scene,NULL,light) && probe_radiance(p,center,front).x>.5f);
    assert(renderer_probes(r,p,1,1));
    unsigned lit=red_pixel(r,w,(Camera){0},settings);
    printf("Probe bounce %u -> %u\n",dark,lit);
    assert(lit>dark+20);
    assert(renderer_probes(r,NULL,0,0));
    w->material[lamp].emission=0;
    for(unsigned i=0;i<16;i++) assert(probes_step(p,scene,NULL,light));
    assert(probe_radiance(p,center,back).x<.01f);
    arena_free(&a);
}
