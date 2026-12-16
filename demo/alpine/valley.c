#include "alpine.h"

bool valley_create(Valley *v,Arena *a,Renderer *r,World *w) {
    *v=(Valley){.seed=879,.x=INT32_MAX,.z=INT32_MAX};
    v->terrain=terrain_create(a,alpine_height,&v->seed);
    v->items=TAKE(a,Placement,91*91+125*125);
    return v->terrain && v->items && village(r,w);
}
bool valley_frame(Valley *v,Renderer *r,World *w,Jobs *jobs,Camera cam,float dt) {
    if(!terrain_tiles(v->terrain)) {
        if(!terrain_stream(v->terrain,r,w,jobs,cam.position)) return false;
    } else if(!terrain_tick(v->terrain,r,w,cam.position,8)) return false;
    int x=(int)floorf(cam.position.x/24+.5f)*24;
    int z=(int)floorf(cam.position.z/24+.5f)*24;
    if(!forest(v,r,x,z)) return false;
    v->time+=dt;
    float angle=.61f+v->time*.021f;
    float clouds=.46f-.44f*cosf(v->time*.048f+v->weather);
    Environment env={
        .sun={-.68f*cosf(angle),sinf(angle),.73f*cosf(angle)},
        .time=v->time,.clouds=clouds,.rain=fmaxf(0,(clouds-.64f)*3.65f),
        .fog=.0036f+clouds*.009f,.water_level=0,.water=true,
        .wind=.32f+.62f*clouds,.wave_height=.045f+.064f*clouds,.scattering=1,.contact_distance=.75f,.reflections=true,.taa=true,.auto_exposure=true
    };
    return renderer_environment(r,&env);
}
