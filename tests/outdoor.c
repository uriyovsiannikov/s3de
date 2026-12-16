#include "../src/dx11/internal.h"
#include "effects.h"

static float height(float x,float z,void *context) {
    (void)context;
    return sinf(x*.1f)+cosf(z*.1f);
}
static unsigned sample(Renderer *r,World *w,Jobs *jobs,Camera c) {
    unsigned pixel;
    assert(render_camera(r,w,jobs,c) && renderer_probe(r,&pixel));
    return pixel&0xffffff;
}
static void terrain_test(Renderer *r,World *w,Jobs *jobs) {
    Arena a;
    assert(arena_init(&a,4*1024*1024));
    Terrain *t=terrain_create(&a,height,NULL);
    assert(t);
    AssetMemory before=renderer_memory(r);
    Camera c={{0,12,0},0,-.55f};
    assert(terrain_stream(t,r,w,jobs,c.position));
    unsigned n=terrain_tiles(t);
    assert(n>9 && n==terrain_generated(t));
    assert(terrain_stream(t,r,w,jobs,c.position) && !terrain_generated(t));
    unsigned clear=sample(r,w,jobs,c);
    assert(r->deferred[0] && r->deferred[1] && r->deferred[2]);
    assert(renderer_stats(r).draws>=3*n);
    Environment rain=r->env;
    rain.clouds=.9f; rain.rain=.8f; rain.sun.y=-.7f;
    assert(renderer_environment(r,&rain));
    unsigned night=sample(r,w,jobs,c);
    assert(clear!=night);
    c.position.x=52;
    assert(terrain_stream(t,r,w,jobs,c.position) && terrain_generated(t)>0 &&
           terrain_generated(t)<terrain_tiles(t));
    c.position.z=-1560;
    assert(terrain_stream(t,r,w,jobs,c.position) && terrain_generated(t)==terrain_tiles(t));
    n=terrain_tiles(t);
    c.position.z=3072;
    assert(terrain_tick(t,r,w,c.position,3) && terrain_busy(t));
    unsigned updates=0,needed=terrain_generated(t);
    ULONGLONG deadline=GetTickCount64()+5000;
    while(terrain_busy(t)) {
        assert(GetTickCount64()<deadline && terrain_tiles(t)==n);
        assert(terrain_tick(t,r,w,c.position,3));
        updates++;
        Sleep(1);
    }
    assert(updates>=(needed+2)/3 && terrain_tiles(t)==needed);
    assert(terrain_stream(t,r,w,jobs,c.position) && !terrain_generated(t));
    size_t bytes=renderer_memory(r).mesh_bytes;
    c.position.z+=3072;
    assert(terrain_stream(t,r,w,jobs,c.position));
    assert(renderer_memory(r).mesh_bytes==bytes);
    c.position.z+=3072;
    assert(terrain_tick(t,r,w,c.position,1) && terrain_busy(t));
    terrain_clear(t,r,w);
    assert(!terrain_busy(t));
    assert(!terrain_tiles(t) && renderer_memory(r).mesh_bytes==before.mesh_bytes);
    arena_free(&a);
}
static void contact_test(Renderer *r,World *w,Jobs *jobs) {
    Environment env={.sun={.78f,.3f,-.55f},.contact_distance=.75f};
    assert(renderer_environment(r,&env));
    Camera c={0};
    debug_view(r,VIEW_CONTACT);
    block(w,(Vec3){0,0,4},(Vec3){2,2,1});
    unsigned open=sample(r,w,jobs,c)&255;
    block(w,(Vec3){.25f,.095f,2.84f},(Vec3){.12f,.18f,.035f});
    unsigned shadow=sample(r,w,jobs,c)&255;
    env.contact_distance=0;
    assert(renderer_environment(r,&env));
    unsigned disabled=sample(r,w,jobs,c)&255;
    printf("Contact ray clear / blocked / off: %u %u %u\n",open,shadow,disabled);
    fflush(stdout);
    assert(open==255 && shadow<80 && disabled==open);
    debug_view(r,VIEW_FINAL);
    world_reset(w);
}
void test_outdoor(Renderer *r,World *w,Jobs *jobs) {
    world_reset(w);
    Environment e={.sun={.4f,.7f,-.2f},.fog=.005f,.reflections=true};
    assert(renderer_environment(r,&e));
    assert(renderer_resize(r,128,96));
    contact_test(r,w,jobs);
    assert(renderer_environment(r,&e));
    terrain_test(r,w,jobs);
    assert(renderer_environment(r,&e));
    Camera c={{0,3,0},0,-.55f};
    unsigned id=block(w,(Vec3){0,-3,6},(Vec3){14,1,16});
    w->surface[id].roughness=.13f;
    unsigned base=sample(r,w,jobs,c);
    Projection p={{0,-2,8},1,{14,1,16},0,{1,0,0},0};
    assert(renderer_projections(r,&p,1));
    unsigned decal=sample(r,w,jobs,c);
    assert(decal!=base);
    p=(Projection){{0,1.8f,2},.8f,{2,2,.75f},.1f,{0,1,0},0};
    assert(renderer_projections(r,&p,1));
    unsigned glass=sample(r,w,jobs,c);
    assert(glass!=base && glass!=decal);
    assert(renderer_projections(r,NULL,0));
    e.water=true;
    assert(renderer_environment(r,&e) && sample(r,w,jobs,c)!=base);
    e.auto_exposure=e.taa=true;
    assert(renderer_environment(r,&e));
    sample(r,w,jobs,c);
    sample(r,w,jobs,c);
    assert(r->post.sequence==2 && r->post.history[1].srv && r->post.meter[1].srv);
    assert(renderer_resize(r,129,99));
    sample(r,w,jobs,c);
    assert(r->post.sequence==1);
    assert(renderer_environment(r,NULL));
    world_reset(w);
    puts("Terrain streaming, parallel cascades, weather, projections, lake and TAA OK");
}
