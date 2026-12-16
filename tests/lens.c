#include "effects.h"
#include "../src/dx11/internal.h"
void test_lens(Renderer *r,World *w) {
    world_reset(w);
    Environment night={.sun={0,-1,0},.taa=true};
    assert(renderer_environment(r,&night));
    assert(fabsf(photographic_exposure(2,.01f,100,1)-1.f/240)<1e-6f);
    assert(!renderer_resolution(r,&(ResolutionPolicy){.25f,1,16}));
    assert(renderer_resolution(r,&(ResolutionPolicy){.625f,.625f,0}));
    assert(renderer_lens(r,(Lens){4,3,.5f,.5f}));
    unsigned pixel;
    Camera camera={{0},.3f,.45f};
    for(int i=0;i<3;i++) {
        camera.yaw+=.01f;
        assert(render_camera(r,w,NULL,camera) && renderer_probe(r,&pixel));
    }
    assert(renderer_scale(r)==.625f && r->width<r->output_w && r->post.history[0].width==r->output_w);
    Timeline saved=r->timer.last;
    assert(renderer_resolution(r,&(ResolutionPolicy){.5f,1,16}));
    r->timer.last=(Timeline){.frame=saved.frame+16,.gpu={30}};
    assert(resolution_tick(r) && renderer_scale(r)==.5625f);
    r->timer.last=(Timeline){.frame=saved.frame+32,.gpu={6}};
    assert(resolution_tick(r) && renderer_scale(r)==.625f);
    r->timer.last=saved;
    assert(renderer_resolution(r,NULL) && renderer_lens(r,(Lens){0}));
    night.taa=false;
    assert(renderer_environment(r,&night));
    Camera moon={{0},atan2f(.26f,.83f),atan2f(.41f,hypotf(.26f,.83f))};
    unsigned dark=red_pixel(r,w,moon,(RenderSettings){.exposure=1});
    assert(renderer_lens(r,(Lens){.moon_phase=.5f}));
    unsigned full=red_pixel(r,w,moon,(RenderSettings){.exposure=1});
    printf("Moon phases %u -> %u\n",dark,full);
    assert(full>dark+50 && renderer_lens(r,(Lens){0}));
    assert(renderer_environment(r,NULL) && render_camera(r,w,NULL,camera));
    assert(r->width==r->output_w && renderer_scale(r)==1);
    puts("Temporal upscale, physical exposure and native restore OK");
}
