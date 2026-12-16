#include "scene.h"
#include <stdlib.h>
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
    for(int z=0;z<20;z++) for(int x=-14;x<=14;x++) {
        float h=.22f+.16f*(1+cosf(x*.7f+z))+.09f*abs(x);
        if(abs(x)>3) h+=.17f*((x*x+z*13)%11);
        solid(w,(Vec3){x*1.6f,h,z*1.6f},(Vec3){.69f,h,.69f},(Vec3){.57f,.68f,.84f});
    }
    for(unsigned i=0;i<LAMPS;i++) {
        Entity pivot=spawn(w,(Vec3){(i%3)*7.f-7,3.7f,i/3*4.f});
        Entity child={ids[i],w->generation[ids[i]]};
        if(!alive(w,pivot) || !set_parent(w,child,pivot)) return false;
    }
    for(int i=-1;i<=1;i++) {
        unsigned id=solid(w,(Vec3){i*2.4f,5+2*i,-2},(Vec3){.36f,.36f,.36f},
                          (Vec3){1,.55f,.15f});
        w->body[id].inverse_mass=1;
        w->body[id].restitution=.72f;
    }
    if(!demo_assets(r,w,ids,floor_id)) return false;
    animate(w,ids,0);
    return true;
}
void animate(World *w,const unsigned ids[LAMPS],float t) {
    const Vec3 palette[]={{.12f,2,4},{4,.55f,.13f},{2,.18f,4}};
    for(unsigned i=0;i<LAMPS;i++) {
        unsigned id=ids[i];
        float phase=t*.7f+i*2.4f;
        w->local[id].position=(Vec3){3*sinf(phase),cosf(phase),2*cosf(phase)};
        w->local[id].rotation=axis_angle((Vec3){1,0,1},.4f*sinf(phase));
        w->light[id]=(Light){palette[i%3],7};
        w->box[id].color=palette[i%3];
        w->mask[id]|=LIGHT;
        w->box[id].yaw=phase;
    }
}
