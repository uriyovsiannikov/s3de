#include "../core/editor.h"
#include <string.h>
static unsigned part(Document *d,unsigned *next,unsigned parent,const wchar_t *name,
                     Vec3 pos,Vec3 size,Vec3 color) {
    unsigned i=(*next)++;
    Object *o=d->items+i;
    *o=object_default(name,pos);
    o->parent=parent;
    o->box.size=o->body.half=size;
    o->box.color=color;
    return i;
}
static unsigned group(Document *d,unsigned *next,const wchar_t *name,Vec3 pos) {
    unsigned i=(*next)++;
    d->items[i]=object_default(name,pos);
    d->items[i].mask=POSITION;
    return i;
}
void starter(Document *d) {
    memset(d,0,sizeof(*d));
    d->camera=(Camera){{6.6f,6.6f,-9.6f},-.52f,-.39f};
    d->sun=(Vec3){.63f,.74f,-.42f};
    const Vec3 red={.79f,.104f,.048f},ivory={.97f,.88f,.72f},iron={.045f,.084f,.12f};
    const Vec3 grass={.22f,.47f,.25f},slate={.19f,.24f,.28f},oak={.54f,.29f,.126f};
    unsigned n=0;
    unsigned island=part(d,&n,NO_ID,L"Island",(Vec3){0,-.55f,1},(Vec3){6,.65f,4.6f},slate);
    d->items[island].mask|=COLLIDER;
    unsigned lawn=part(d,&n,NO_ID,L"Meadow",(Vec3){0,.16f,1},(Vec3){5.9f,.12f,4.48f},grass);
    d->items[lawn].mask|=COLLIDER;
    unsigned tower=group(d,&n,L"Lighthouse",(Vec3){-1,.28f,1});
    unsigned lamp=part(d,&n,tower,L"Beacon",(Vec3){0,6.45f,0},(Vec3){.7f,.63f,.7f},(Vec3){1,.55f,.13f});
    d->items[lamp].mask|=LIGHT;
    d->items[lamp].light=(Light){{4,1.8f,.45f},6};
    d->items[lamp].material.emission=3;
    unsigned dock=group(d,&n,L"Boardwalk",(Vec3){2,0,-3.3f});
    unsigned grove=group(d,&n,L"Pines",(Vec3){0});
    unsigned crate=part(d,&n,NO_ID,L"Cargo crate",(Vec3){2,1.24f,-1},(Vec3){.58f,.58f,.58f},oak);
    d->items[crate].mask|=COLLIDER;
    d->items[crate].body.inverse_mass=1;
    unsigned rocks=group(d,&n,L"Breakwater",(Vec3){0});
    for(int i=0;i<5;i++) {
        float r=1.36f-i*.11f;
        part(d,&n,tower,L"Masonry",(Vec3){0,.55f+1.1f*i,0},(Vec3){r,.55f,r},i%2?red:ivory);
        part(d,&n,tower,L"Window",(Vec3){0,.55f+1.1f*i,-r},(Vec3){.2f,.33f,.04f},iron);
    }
    part(d,&n,tower,L"Gallery",(Vec3){0,5.63f,0},(Vec3){1.43f,.14f,1.43f},iron);
    for(int j=0;j<4;j++) part(d,&n,tower,L"Frame",(Vec3){j%2?.8f:-.8f,6.4f,j/2?.8f:-.8f},
                               (Vec3){.064f,.72f,.064f},iron);
    for(int j=0;j<4;j++) {
        float r=1.18f-j*.28f;
        part(d,&n,tower,L"Roof",(Vec3){0,7.19f+j*.19f,0},(Vec3){r,.1f,r},red);
    }
    for(int j=0;j<14;j++) {
        float z=-.4f*j;
        part(d,&n,dock,L"Plank",(Vec3){0,.19f,z},(Vec3){1,.095f,.19f},oak);
        if(j%4==0) for(int k=-1;k<=1;k+=2)
            part(d,&n,dock,L"Post",(Vec3){k*.9f,-.1f,z},(Vec3){.092f,.76f,.092f},iron);
    }
    for(int j=0;j<13;j++) {
        float x=j<7?-4.6f+(j%3)*.95f:3.35f+(j%3)*.8f;
        float z=j<7?-2+j*1.03f:.25f+(j-7)*.88f;
        float h=1.1f+.37f*sinf(j*7.7f);
        part(d,&n,grove,L"Trunk",(Vec3){x,.77f,z},(Vec3){.13f,.61f,.13f},oak);
        for(int k=0;k<3;k++) {
            float r=h*(.66f-k*.16f);
            unsigned id=part(d,&n,grove,L"Canopy",(Vec3){x,.73f+h*(.52f+k*.68f),z},
                (Vec3){r,h*.45f,r},(Vec3){.035f+k*.025f,.18f+k*.08f,.13f+k*.03f});
            d->items[id].box.yaw=.35f*j;
        }
    }
    for(int j=0;j<18;j++) {
        float x=6*cosf(j*.349f),z=1+4.7f*sinf(j*.349f);
        if(z<0 && fabsf(x-2)<1.5f) continue;
        unsigned i=part(d,&n,rocks,L"Rock",(Vec3){x,-.4f,z},(Vec3){1,.64f,.9f},slate);
        d->items[i].transform.rotation=axis_angle((Vec3){1,2,1},j*.72f);
    }
}
