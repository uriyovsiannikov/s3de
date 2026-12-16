#include "effects.h"

void test_hdr(Renderer *r,World *w) {
    world_reset(w);
    Camera camera={0};
    RenderSettings settings={.exposure=.1f};
    unsigned id=block(w,(Vec3){0,0,3},(Vec3){.12f,.25f,.2f});
    w->material[id].emission=2;
    unsigned low=red_pixel(r,w,camera,settings);
    w->material[id].emission=8;
    unsigned high=red_pixel(r,w,camera,settings);
    settings.exposure=1;
    unsigned exposed=red_pixel(r,w,camera,settings);
    printf("HDR: %u -> %u -> %u\n",low,high,exposed);
    assert(low>100 && low<175 && high>low+40 && exposed>high+15);
    assert(renderer_stats(r).post_draws==1);
    w->local[id].position.x=.33f;
    unsigned sky=red_pixel(r,w,camera,settings);
    settings.bloom=.6f;
    unsigned halo=red_pixel(r,w,camera,settings);
    printf("Bloom: %u -> %u\n",sky,halo);
    assert(halo>sky+15 && renderer_stats(r).post_draws==4);
    settings.bloom=0;
    assert(red_pixel(r,w,camera,settings)==sky);
    settings.exposure=NAN;
    assert(!renderer_settings(r,settings));
    assert(renderer_settings(r,render_defaults()));
}
