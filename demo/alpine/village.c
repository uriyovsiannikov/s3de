#include "alpine.h"

static const Vec3 plaster={.89f,.72f,.45f},tile={.44f,.055f,.022f};
static const Vec3 timber={.125f,.045f,.017f},gold={1,.41f,.07f};

static unsigned piece(World *w,Vec3 p,Vec3 half,Vec3 color,float angle) {
    unsigned id=spawn(w,p).id;
    if(id==UINT32_MAX) return id;
    w->mask[id]|=BOX;
    w->box[id]=(Box){half,0,color};
    w->local[id].rotation=axis_angle((Vec3){0,0,1},angle);
    return id;
}
static void cabin(World *w,float x,float z,float h) {
    piece(w,(Vec3){x,4+h,z},(Vec3){2.4f,h,2.4f},plaster,0);
    for(int s=-1;s<=1;s+=2) {
        piece(w,(Vec3){x+s*1.35f,4+2*h+.78f,z},(Vec3){1.79f,.18f,2.93f},tile,-s*.62f);
        piece(w,(Vec3){x+s*2.35f,4+h,z-2.42f},(Vec3){.13f,h,.13f},timber,0);
        piece(w,(Vec3){x+s*1.32f,5.72f,z-2.42f},(Vec3){.55f,.83f,.05f},timber,0);
        unsigned id=piece(w,(Vec3){x+s*1.32f,5.72f,z-2.5f},(Vec3){.42f,.7f,.03f},gold,0);
        if(id<UINT32_MAX) w->material[id].emission=2;
    }
    for(int i=0;i<8;i++)
        piece(w,(Vec3){x,4+2*h+i*.2f,z},(Vec3){2.23f-i*.276f,.11f,2.38f},timber,0);
}
bool village(Renderer *r,World *w) {
    cabin(w,15,4,1.93f);
    cabin(w,26,6,2.47f);
    piece(w,(Vec3){21,9,4},(Vec3){1.9f,5,1.9f},plaster,0);
    for(int i=0;i<3;i++)
        piece(w,(Vec3){21,8+i*2.3f,2.08f},(Vec3){.48f,.78f,.07f},timber,0);
    piece(w,(Vec3){21,14,4},(Vec3){2.54f,.34f,2.54f},timber,0);
    for(int x=-1;x<=1;x+=2) for(int z=-1;z<=1;z+=2)
        piece(w,(Vec3){21+x*1.78f,15.7f,4+z*1.78f},(Vec3){.14f,1.5f,.14f},timber,0);
    for(int i=0;i<18;i++) {
        float width=2.6f-i*.143f;
        piece(w,(Vec3){21,17+i*.27f,4},(Vec3){width,.15f,width},tile,0);
    }
    unsigned id=piece(w,(Vec3){21,15.6f,4},(Vec3){.72f,.89f,.72f},gold,0);
    if(id==UINT32_MAX) return false;
    w->material[id].emission=6;
    w->mask[id]|=LIGHT;
    w->light[id]=(Light){{6,2,.4f},12};
    for(int i=0;i<24;i++) {
        float z=-2-i*.57f,y=fmaxf(1,4.2f-i*.22f);
        unsigned plank=piece(w,(Vec3){21,y,z},(Vec3){1.65f,.14f,.275f},timber,0);
        if(plank==UINT32_MAX) return false;
        w->surface[plank]=(Surface){.15f,.23f,0,1};
        if(i%4==3) for(int s=-1;s<=1;s+=2)
            piece(w,(Vec3){21+s*1.6f,y*.5f,z},(Vec3){.14f,y*.5f+.78f,.14f},timber,0);
    }
    Projection p[]={
        {{21,15.65f,4},.22f,{1.75f,1.28f,1.75f},.23f,{.1f,.5f,.69f},0},
        {{21,13.55f,2.1f},.96f,{1.92f,.16f,.2f},0,{.58f,.065f,.02f},0}
    };
    return renderer_projections(r,p,2);
}
