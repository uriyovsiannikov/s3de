#include "scene.h"

static const Vec3 stone={.76f,.72f,.61f}, brass={.88f,.42f,.11f};
static const Vec3 blue={.06f,.16f,.22f}, gold={1,.55f,.18f}, ice={.17f,.83f,1};

static PrefabNode part(Vec3 p,Vec3 h,Vec3 color,float glow,bool solid) {
    return (PrefabNode){.mask=BOX|(solid?COLLIDER:0),.parent=UINT32_MAX,
        .local=transform_at(p),.box={h,0,color},.body={.half=h},
        .surface=glow?default_surface():(Surface){.55f,.32f,0,1},.material={0,1,glow}};
}
static void block(World *w,Vec3 p,Vec3 h,Vec3 color,float glow,bool solid) {
    PrefabNode node=part(p,h,color,glow,solid);
    Entity e;
    instantiate(w,&node,1,(Vec3){0},&e);
}
static void ring(World *w,float y,float z,float radius,float thickness,Vec3 color,float glow,int count) {
    for(int i=0;i<count;i++) {
        float a=(i+.5f)*3.14159265f/32;
        Vec3 p={radius*cosf(a),y+radius*sinf(a),z};
        PrefabNode node=part(p,(Vec3){thickness,radius*.0505f,thickness},color,glow,false);
        node.local.rotation=axis_angle((Vec3){0,0,1},a);
        Entity e;
        instantiate(w,&node,1,(Vec3){0},&e);
    }
}
static bool pier(World *w,float x,float z) {
    PrefabNode nodes[]={
        part((Vec3){0,2.4f,0},(Vec3){.5f,2.4f,.55f},stone,0,true),
        part((Vec3){0,.36f,0},(Vec3){.76f,.36f,.81f},blue,0,true),
        part((Vec3){0,.76f,0},(Vec3){.7f,.06f,.75f},brass,0,false),
        part((Vec3){0,4.55f,0},(Vec3){.74f,.25f,.79f},blue,0,false),
        part((Vec3){0,4.23f,0},(Vec3){.62f,.07f,.67f},gold,.65f,false),
        part((Vec3){0,2.53f,-.56f},(Vec3){.22f,1.66f,.04f},blue,0,false),
        part((Vec3){0,2.62f,-.62f},(Vec3){.034f,1.27f,.04f},gold,2,false)
    };
    Entity ids[7];
    return instantiate(w,nodes,7,(Vec3){x,0,z},ids);
}
bool hall(World *w) {
    block(w,(Vec3){0,10.6f,12},(Vec3){11,.25f,22},blue,0,true);
    for(int i=-3;i<=3;i++)
        block(w,(Vec3){i*1.35f,10.3f,12},(Vec3){.48f,.05f,22},ice,.68f,false);
    for(int side=-1;side<=1;side+=2) {
        block(w,(Vec3){side*10.6f,5,12},(Vec3){.3f,5.5f,22},blue,0,true);
        block(w,(Vec3){side*7.7f,5,12},(Vec3){2.58f,.26f,22},stone,0,true);
        block(w,(Vec3){side*5.08f,5,12},(Vec3){.045f,.09f,22},gold,1.4f,false);
        block(w,(Vec3){side*2.7f,.012f,12},(Vec3){.04f,.012f,22},gold,.7f,false);
        for(int i=0;i<8;i++) {
            float z=-5+i*5.f;
            if(!pier(w,side*5.3f,z)) return false;
            block(w,(Vec3){side*10.27f,2.6f,z},(Vec3){.07f,1.77f,1.4f},ice,1,false);
            for(int j=-2;j<=2;j++)
                block(w,(Vec3){side*10.15f,2.6f,z+j*.56f},(Vec3){.06f,1.82f,.044f},brass,0,false);
        }
    }
    for(int i=0;i<8;i++) {
        float z=-5+i*5.f;
        ring(w,4.8f,z,5.3f,.33f,stone,0,32);
        ring(w,4.8f,z-.36f,5.14f,.041f,gold,1.6f,32);
    }
    block(w,(Vec3){0,5,34},(Vec3){11,5.5f,.3f},blue,0,true);
    block(w,(Vec3){0,5,-10},(Vec3){11,5.5f,.3f},blue,0,true);
    for(int i=0;i<4;i++)
        block(w,(Vec3){0,i*.16f+.08f,9},(Vec3){2.3f-i*.26f,.08f,2.3f-i*.26f},i%2?blue:brass,0,true);
    ring(w,3.55f,9,2.85f,.14f,brass,0,64);
    ring(w,3.55f,8.85f,2.85f,.04f,ice,3,64);
    ring(w,3.55f,9,2.42f,.05f,gold,1.3f,64);
    return w->head!=UINT32_MAX;
}
