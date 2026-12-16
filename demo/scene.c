#include "scene.h"
#include <math.h>

static unsigned cube(World *w,Vec3 p,Vec3 half,Vec3 color) {
    Entity e=spawn(w,p);
    w->box[e.id]=(Box){half,0,color};
    w->mask[e.id]|=BOX;
    return e.id;
}

static unsigned solid(World *w,Vec3 p,Vec3 half,Vec3 color) {
    unsigned id=cube(w,p,half,color);
    w->mask[id]|=COLLIDER;
    w->body[id].half=half;
    return id;
}

bool scene(Renderer *r,World *w,unsigned ids[LAMPS]) {
    for(unsigned i=0;i<LAMPS;i++)
        ids[i]=cube(w,(Vec3){0},(Vec3){.16f,.16f,.16f},(Vec3){1,1,1});
    unsigned floor_id=solid(w,(Vec3){0,-1,13},(Vec3){28,1,30},(Vec3){.32f,.38f,.51f});
    if(!hall(w)) return false;
    for(unsigned i=0;i<LAMPS;i++) {
        Vec3 pos={(i%3)*3.95f-3.95f,i%3==1?7.2f:3.4f,i/3*5.f-5};
        if(i==10) pos=(Vec3){0,3.55f,9};
        Entity pivot=spawn(w,pos);
        Entity child={ids[i],w->generation[ids[i]]};
        if(!alive(w,pivot) || !set_parent(w,child,pivot)) return false;
    }
    if(!demo_assets(r,w,ids,floor_id)) return false;
    w->box[ids[10]].size=(Vec3){1.12f,1.96f,1.12f};
    animate(w,ids,0);
    return true;
}
void animate(World *w,const unsigned ids[LAMPS],float t) {
    const Vec3 palette[]={{4,1.95f,.72f},{.4f,2.3f,3.5f},{4,1.95f,.72f}};
    for(unsigned i=0;i<LAMPS;i++) {
        unsigned id=ids[i];
        float phase=t*.7f+i*2.4f;
        w->local[id].position=(Vec3){0,.14f*cosf(phase),0};
        w->local[id].rotation=axis_angle((Vec3){1,0,1},.14f*sinf(phase));
        w->light[id]=(Light){palette[i%3],i==10?11:8};
        w->box[id].color=i%3==1?(Vec3){.05f,.85f,1}:(Vec3){1,.55f,.16f};
        w->mask[id]|=LIGHT;
        w->box[id].yaw=phase;
    }
}
