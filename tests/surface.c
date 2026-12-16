#include "effects.h"

void test_material(Renderer *,World *,unsigned);
void test_probes(Renderer *,World *);
void test_regions(Renderer *,World *);
void test_lens(Renderer *,World *);
void test_surface(Renderer *r,World *w) {
    world_reset(w);
    Camera camera={0};
    RenderSettings settings={.exposure=1};
    unsigned id=block(w,(Vec3){0,0,4},(Vec3){2,2,1});
    unsigned lamp=spawn(w,(Vec3){0,0,1}).id;
    w->mask[lamp]|=LIGHT;
    w->light[lamp]=(Light){{.5f,.5f,.5f},8};
    w->surface[id]=(Surface){0,.95f,0,1};
    unsigned diffuse=red_pixel(r,w,camera,settings);
    w->surface[id].metallic=1;
    unsigned rough=red_pixel(r,w,camera,settings);
    w->surface[id].roughness=.3f;
    unsigned glossy=red_pixel(r,w,camera,settings);
    printf("Diffuse / rough metal / polished: %u %u %u\n",diffuse,rough,glossy);
    assert(diffuse>rough+10 && glossy>rough+40);
    uint32_t pixels[TEX_SIZE*TEX_SIZE];
    for(unsigned i=0;i<TEX_SIZE*TEX_SIZE;i++) pixels[i]=0xffa080ff;
    unsigned map=texture_upload(r,pixels);
    assert(map<MAX_TEXTURES);
    w->surface[id].normal_map=map;
    unsigned tilted=red_pixel(r,w,camera,settings);
    printf("Tilted normal: %u\n",tilted);
    assert(tilted+40<glossy);
    w->surface[id].normal_scale=0;
    assert(red_pixel(r,w,camera,settings)==glossy);

    w->surface[id]=default_surface();
    w->light[lamp].radius=0;
    block(w,(Vec3){.32f,0,2.85f},(Vec3){.24f,1,.15f});
    unsigned open=red_pixel(r,w,camera,settings);
    settings.occlusion=1;
    unsigned contact=red_pixel(r,w,camera,settings);
    printf("GTAO: %u -> %u\n",open,contact);
    fflush(stdout);
    assert(contact+4<open && renderer_stats(r).post_draws==2);

    world_reset(w);
    Camera top={{0,4,0},0,-1.57079633f};
    block(w,(Vec3){0,-1,0},(Vec3){5,1,5});
    block(w,(Vec3){2.06f,3.5f,-.875f},(Vec3){.24f,.05f,.24f});
    settings.occlusion=0;
    unsigned hard=red_pixel(r,w,top,settings);
    settings.shadow_softness=3;
    unsigned soft=red_pixel(r,w,top,settings);
    printf("Shadow edge: %u -> %u\n",hard,soft);
    fflush(stdout);
    assert(soft>85 && soft+5<hard);
    test_material(r,w,map);
    test_probes(r,w);
    test_regions(r,w);
    test_lens(r,w);
    assert(renderer_settings(r,render_defaults()));
}
