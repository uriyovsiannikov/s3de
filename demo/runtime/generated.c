#include "../../src/dx11/internal.h"
#include "generated.h"

static bool alpine(Generated *g,Stage *s) {
    World *w=s->world;
    Life *l=&g->life;
    l->valley=&g->valley;
    if(!valley_create(&g->valley,&g->arena,s->gpu,w) ||
       !figure_build(w,&l->player,false) || !herd_create(l,&g->arena,w) ||
       !props_create(l,&g->arena,w)) return false;
    player_reset(l,&g->camera);
    player_step(l,w,&g->camera,(Vec3){0},false,0);
    herd_step(l,w,0);
    return true;
}
void sample_close(Stage *s) {
    Generated *g=s->generated;
    if(!g) return;
    Renderer *r=s->gpu;
    if(g->kind==ALPINE) {
        audio_close(g->life.device);
        background_join(&g->valley.foliage);
        if(g->valley.terrain) terrain_clear(g->valley.terrain,r,s->world);
    }
    if(g->kind==HARBOR) harbor_destroy(&g->harbor);
    if(g->kind==MERIDIAN) demo_unload();
    for(unsigned i=0;i<3;i++) population_clear(r,i);
    renderer_probes(r,NULL,0,0);
    renderer_lens(r,(Lens){0});
    renderer_projections(r,NULL,0);
    r->sparks.count=0;
    for(unsigned i=1;i<MAX_MESHES;i++) if(g->meshes[i]) release_slot(r,true,i);
    for(unsigned i=1;i<MAX_TEXTURES;i++) if(g->textures[i]) release_slot(r,false,i);
    Arena a=g->arena;
    s->generated=NULL;
    arena_free(&a);
}
bool generate(Stage *s,unsigned kind) {
    generated_close(s);
    World *w=s->world;
    world_reset(w);
    if(!kind) return true;
    if(kind>MERIDIAN) return false;
    Arena a;
    if(!arena_init(&a,16*1024*1024)) return false;
    Generated *g=s->generated=TAKE(&a,Generated,1);
    g->arena=a;
    g->kind=kind;
    Renderer *r=s->gpu;
    for(unsigned i=1;i<MAX_MESHES;i++) g->meshes[i]=!r->meshes[i].vertices;
    for(unsigned i=1;i<MAX_TEXTURES;i++) g->textures[i]=!r->occupied[i];
    bool ok=false;
    if(kind==ALPINE) ok=alpine(g,s);
    if(kind==HARBOR) {
        ok=harbor_create(&g->harbor,&g->arena,r,w,s->jobs) && harbor_motion(&g->harbor,0);
        g->camera=g->harbor.camera;
        g->first=g->harbor.first_authored;
    }
    if(ok && kind==HARBOR) {
        g->end=w->head;
        while(ok && regions_busy(g->harbor.land)) {
            Sleep(1);
            ok=regions_tick(g->harbor.land,r,w,(GlobalPoint){30,4,23});
        }
    }
    if(kind==MERIDIAN) {
        ok=scene(r,w,g->lamps) && flight_frame(r,w,0);
        g->camera=(Camera){{0,2.25f,-4},0,.11f};
    }
    for(unsigned i=1;i<MAX_MESHES;i++) g->meshes[i]&=r->meshes[i].vertices!=NULL;
    for(unsigned i=1;i<MAX_TEXTURES;i++) g->textures[i]&=r->occupied[i];
    if(!g->end) g->end=w->head;
    g->base=world_create_limit(&g->arena,w->limit);
    if(ok && g->base && world_copy(g->base,w)) return true;
    generated_close(s);
    return false;
}
