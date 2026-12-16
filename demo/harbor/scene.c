#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "harbor.h"

bool harbor_banks(Harbor *);
Camera harbor_view(void) { return (Camera){{29.7f,4.2f,23},-.035f,-.095f}; }
static bool refresh(Harbor *h) {
    wchar_t file[MAX_PATH];
    if(!harbor_path(file,L"beacon.s3bc")) return false;
    if(project_mounted() || GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES) return script_load(h->script,file);
    unsigned line;
    return harbor_path(file,L"beacon.s3s") && script_refresh(h->script,file,&line);
}
bool harbor_create(Harbor *h,Arena *arena,Renderer *gpu,World *world,Jobs *jobs) {
    *h=(Harbor){.arena=arena,.gpu=gpu,.world=world,.jobs=jobs,.camera=harbor_view()};
    h->land=regions_create(arena,0);
    h->script=script_create(arena);
    unsigned char *storage=arena_take(arena,65536,16);
    if(!storage || !h->land || !h->script || !refresh(h)) return false;
    h->streams=(Arena){.data=storage,.capacity=65536};
    if(!regions_tick(h->land,gpu,world,(GlobalPoint){30,4,23}) ||
       !harbor_assets(h)) return false;
    h->first_authored=world->head;
    if(!harbor_build(h) || !harbor_banks(h)) return false;
    h->physics=physics_create(arena,world);
    Entity lamp={h->beacon,world->generation[h->beacon]};
    h->pulse=script_start(arena,h->script,world,lamp,NULL);
    return h->physics && h->pulse && renderer_lens(gpu,(Lens){18,.35f,.2f,.47f});
}
static bool stream(Harbor *h) {
    GlobalPoint base=regions_origin(h->land);
    Vec3 eye=h->camera.position;
    GlobalPoint global={base.x+eye.x,eye.y,base.z+eye.z};
    if(!regions_tick(h->land,h->gpu,h->world,global)) return false;
    GlobalPoint next=regions_origin(h->land);
    if(next.x!=base.x || next.z!=base.z) {
        h->camera.position=regions_local(h->land,global);
        if(!harbor_forest(h)) return false;
        if(fabs(next.x)<=128 && fabs(next.z)<=128) {
            if(!harbor_banks(h)) return false;
        } else {
            population_clear(h->gpu,1);
            population_clear(h->gpu,2);
        }
    }
    int levels=geometry_pump(h->stream,h->gpu,0,10);
    if(levels<0) return false;
    h->levels=levels;
    bool poll=!project_mounted() && h->frame%60==0;
    resources_pump(h->assets,poll);
    if(poll) refresh(h);
    return true;
}
bool harbor_update(Harbor *h,float dt) {
    if(!stream(h) || (dt>0 && !harbor_motion(h,dt))) return false;
    Environment e={.sun={-.46f,h->night?-.35f:.32f,.81f},.time=h->time,.clouds=.39f,
        .water=true,.taa=true,.reflections=true,.auto_exposure=true,.fog=.012f,
        .wave_height=.085f,.wind=.35f,.scattering=1,.contact_distance=.5f};
    if(!renderer_environment(h->gpu,&e)) return false;
    // Only the static tower, piles and settlement participate in the probe BVH.
    float emission=h->world->material[h->beacon].emission;
    if(emission!=h->last_emission || h->night!=h->last_night) h->bounces=5;
    if(h->bounces) {
        ProbeLight light={{.032f,.054f,.09f},e.sun,{.65f,.38f,.17f},.25f};
        if(h->night) { light.sky=vscale(light.sky,.12f); light.sun_color=(Vec3){0}; }
        if(!probes_step(h->grid,h->physics,h->jobs,light) ||
           !renderer_probes(h->gpu,h->grid,.55f,.7f)) return false;
        h->bounces--;
        h->last_night=h->night;
        h->last_emission=emission;
    }
    h->frame++;
    return true;
}
bool harbor_frame(Harbor *h,float dt) {
    return harbor_update(h,dt) && render_camera(h->gpu,h->world,h->jobs,h->camera);
}
