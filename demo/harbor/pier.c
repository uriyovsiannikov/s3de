#include "harbor.h"

static const Vec3 iron={.038f,.064f,.084f},red={.73f,.075f,.024f},ivory={.94f,.84f,.62f};
static unsigned part(World *w,Vec3 p,Vec3 half,Vec3 color) {
    unsigned id=spawn(w,p).id;
    w->mask[id]|=BOX;
    w->box[id]=(Box){half,0,color};
    return id;
}
static void ring(World *w,float base,float radius,float height,Vec3 color,unsigned sides) {
    for(unsigned i=0;i<sides;i++) {
        float a=i*6.2831853f/sides;
        Vec3 p={34+radius*sinf(a),base+height*.5f,47+radius*cosf(a)};
        unsigned id=part(w,p,(Vec3){radius*tanf(3.141593f/sides)+.035f,height*.5f,.14f},color);
        w->box[id].yaw=a;
    }
}
static void light(World *w,unsigned id,float power,float radius) {
    w->mask[id]|=LIGHT;
    w->material[id].emission=power;
    w->light[id]=(Light){{4,1.52f,.45f},radius};
}
static void tower(Harbor *h) {
    World *w=h->world;
    ring(w,-3,3.3f,5,iron,14);
    for(int j=0;j<5;j++) {
        ring(w,2+j*2,2.4f-j*.16f,2,j%2?red:ivory,14);
        if(j>0) part(w,(Vec3){34,3+j*2,44.47f+j*.16f},(Vec3){.28f,.52f,.15f},iron);
    }
    unsigned core=part(w,(Vec3){34,6,47},(Vec3){1.6f,6,1.6f},ivory);
    w->mask[core]|=COLLIDER;
    w->body[core].half=w->box[core].size;
    ring(w,12,2.22f,.34f,iron,16);
    ring(w,12.34f,1.55f,.34f,red,16);
    for(int i=0;i<8;i++) {
        float a=i*.78539816f;
        part(w,(Vec3){34+1.5f*sinf(a),13.75f,47+1.5f*cosf(a)},(Vec3){.074f,1.2f,.074f},iron);
    }
    h->beacon=part(w,(Vec3){34,13.7f,47},(Vec3){1,1,1},(Vec3){1,.55f,.14f});
    light(w,h->beacon,6,16);
    for(int j=0;j<6;j++) ring(w,14.8f+.24f*j,1.97f-.33f*j,.25f,red,12);
    part(w,(Vec3){34,16.75f,47},(Vec3){.046f,.92f,.046f},iron);
}
static void quay(Harbor *h) {
    World *w=h->world;
    for(int i=0;i<58;i++) {
        float z=22+i*.4f;
        unsigned plank=part(w,(Vec3){32,1,z},(Vec3){1.48f,.11f,.195f},ivory);
        w->material[plank]=(Material){h->wood,1,0};
        if(i%8) continue;
        for(int side=-1;side<=1;side+=2) {
            float x=32+1.39f*side;
            unsigned pile=part(w,(Vec3){x,-.55f,z},(Vec3){.14f,2.52f,.14f},iron);
            w->mask[pile]|=COLLIDER;
            w->body[pile].half=w->box[pile].size;
            unsigned lamp=part(w,(Vec3){x,2.29f,z},(Vec3){.22f,.36f,.22f},(Vec3){1,.46f,.09f});
            w->mesh[lamp]=resource_slot(h->assets,h->light);
            light(w,lamp,4,4);
        }
    }
}
static bool boats(Harbor *h) {
    World *w=h->world;
    for(unsigned i=0;i<FLOATS;i++) {
        Vec3 p={24.3f+2.35f*(i%3),.25f,28+7.f*(i/3)+1.4f*(i%3)};
        Entity root=spawn(w,p);
        h->boats[i]=root;
        Convex shape={.type=SHAPE_BOX,.half={.62f,.32f,1.36f},.center=p,.rotation.w=1};
        if(!rigid_init(h->hulls+i,shape,480,(PhysicalMaterial){.5f,0})) return false;
        w->mask[root.id]|=BOX;
        w->box[root.id]=(Box){shape.half,0,i%2?red:iron};
        unsigned mast=part(w,(Vec3){0,1.85f,0},(Vec3){.042f,1.8f,.042f},iron);
        if(!set_parent(w,(Entity){mast,w->generation[mast]},root)) return false;
        for(int k=0;k<14;k++) {
            float span=.58f-.04f*k;
            unsigned sail=part(w,(Vec3){span, .8f+.19f*k,0},(Vec3){span,.098f,.034f},k==3||k==4?red:ivory);
            if(!set_parent(w,(Entity){sail,w->generation[sail]},root)) return false;
        }
    }
    return true;
}
bool harbor_build(Harbor *h) {
    if(!world_reserve(h->world,1024)) return false;
    tower(h);
    quay(h);
    return boats(h);
}
