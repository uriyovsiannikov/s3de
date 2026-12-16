#include "effects.h"
#include "../src/effects/pool.h"

void test_particles(Renderer *r,World *w) {
    Arena a;
    assert(arena_init(&a,4096));
    assert(!particles_create(&a,4096,1) && a.used==0);
    Particles *p=particles_create(&a,4,91);
    Emitter e={.position={0,0,4},.color={4,.1f,0},.radius=.5f,.lifetime=1,.rate=2};
    assert(p && !particles_emit(p,&e,.25f) && particles_emit(p,&e,.25f)==1);
    particles_step(p,.5f,(Vec3){0,-8,0});
    assert(p->sparks[0].position.y==-1 && p->sparks[0].fade==.5f);
    assert(particles_burst(p,&e,9)==3);
    particles_step(p,.5f,(Vec3){0});
    assert(particles_count(p)==3);
    particles_step(p,.5f,(Vec3){0});
    assert(!particles_count(p));
    world_reset(w);
    block(w,(Vec3){0,0,3},(Vec3){1,1,.25f});
    RenderSettings settings=render_defaults();
    settings.bloom=0;
    Camera camera={0};
    unsigned base=red_pixel(r,w,camera,settings);
    assert(particles_burst(p,&e,1) && particles_submit(r,p));
    assert(red_pixel(r,w,camera,settings)==base);
    e.position.z=2;
    assert(particles_burst(p,&e,1) && particles_submit(r,p));
    unsigned glow=red_pixel(r,w,camera,settings);
    printf("Particle WARP red %u -> %u\n",base,glow);
    assert(glow>base && glow>200 && red_pixel(r,w,camera,settings)==base);
    assert(renderer_settings(r,render_defaults()));
    world_reset(w);
    arena_free(&a);
}
