#include "../src/dx11/internal.h"
#include "effects.h"

static unsigned pixel(Renderer *r,World *w,Environment e,Camera c) {
    unsigned result;
    assert(renderer_environment(r,&e));
    assert(render_camera(r,w,NULL,c) && renderer_probe(r,&result));
    return result&0xffffff;
}
void test_nature(Renderer *r,World *w) {
    world_reset(w);
    assert(renderer_resize(r,129,99));
    assert(renderer_settings(r,(RenderSettings){.exposure=1}));
    Camera c={0};
    Environment e={.sun={.1f,.32f,.92f},.fog=.042f};
    unsigned id=block(w,(Vec3){0,0,24},(Vec3){20,20,1});
    w->box[id].color=(Vec3){0};
    unsigned dim=pixel(r,w,e,c);
    assert(r->post.mist.width==65 && r->post.mist.height==50);
    e.scattering=1;
    unsigned lit=pixel(r,w,e,c);
    w->box[id].size=(Vec3){.5f,.5f,1};
    unsigned clear=pixel(r,w,e,c);
    printf("Mist ambient / shadow / sun: %u %u %u\n",dim&255,lit&255,clear&255);
    fflush(stdout);
    assert((clear&255)>(dim&255)+15 && (clear&255)>(lit&255)+10);
    e.sun=(Vec3){0,-1,0};
    unsigned dark=pixel(r,w,e,c);
    unsigned lamp=spawn(w,(Vec3){0,0,5}).id;
    w->mask[lamp]|=LIGHT;
    w->light[lamp]=(Light){{7,.1f,.1f},4};
    assert((pixel(r,w,e,c)&255)>(dark&255)+10);
    world_reset(w);
    e=(Environment){.sun={.4f,.7f,-.2f},.water=true,.wave_height=.18f};
    block(w,(Vec3){0,-2,6},(Vec3){14,1,16});
    Camera lake={{0,3,0},0,-.55f};
    unsigned wave=pixel(r,w,e,lake);
    e.time=1.27f;
    assert(pixel(r,w,e,lake)!=wave);
    e.wave_height=0;
    unsigned still=pixel(r,w,e,lake);
    e.time=0;
    assert(pixel(r,w,e,lake)==still);
    e.wave_height=NAN;
    assert(!renderer_environment(r,&e));
    world_reset(w);
    MeshVertex v[]={{{-.12f,-1,0},{0,0,-1},1,1},{{0,1,0},{0,0,-1},1,1},
                    {{.12f,-1,0},{0,0,-1},1,1}};
    unsigned indices[]={0,1,2};
    Placement placement={{0,0,3},1,{1,0,0},0};
    assert(population_set(r,0,v,3,indices,3,&placement,1));
    e=(Environment){.sun={0,1,-1}};
    debug_view(r,VIEW_DEPTH);
    unsigned steady=pixel(r,w,e,c);
    e.wind=1;
    assert(pixel(r,w,e,c)==steady);
    assert(population_foliage(r,0,true));
    unsigned moved=pixel(r,w,e,c);
    assert(steady!=moved && moved==0xffffff);
    e.wind=0;
    assert(pixel(r,w,e,c)==steady);
    population_clear(r,0);
    debug_view(r,VIEW_FINAL);
    assert(renderer_environment(r,NULL) && renderer_settings(r,render_defaults()));
    puts("Half-resolution sunlight, local scattering, lake motion and wind isolation OK");
}
