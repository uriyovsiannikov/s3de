#include "../viewport/view.h"
#include "../ui/ui.h"

static Vec3 vertex(Editor *e,unsigned i,unsigned k) {
    Affine a=e->scene.world->global[e->scene.ids[i].id];
    Vec3 p={(int)(k%17)-8,e->doc->heights[k],(int)(k/17)-8};
    Vec3 s=e->doc->items[i].box.size;
    return vadd(a.position,affine_vector(a,(Vec3){p.x*s.x,p.y*s.y,p.z*s.z}));
}
void terrain_brush(Editor *e,int x,int y,bool lower) {
    if(!current(e) || !current(e)->terrain || e->running || e->game) return;
    float nearest=64*64;
    int at=-1;
    for(int k=0;k<289;k++) {
        Pixel p;
        if(!project(e,vertex(e,e->primary,k),&p)) continue;
        float d=(p.x-x)*(p.x-x)+(p.y-y)*(p.y-y);
        if(d<nearest) { at=k; nearest=d; }
    }
    if(at<0) return;
    for(int i=0;i<289;i++) {
        float dist=hypotf(i%17-at%17,i/17-at/17);
        float weight=fmaxf(0,1-dist/(e->brush+.5f));
        float *h=e->doc->heights+i;
        *h=fminf(24,fmaxf(-12,*h+weight*(lower?-.13f:.13f)));
    }
    sync_scene(e);
}
static float elevation(float x,float z,void *ctx) {
    Document *d=ctx;
    return d->heights[(int)(z+8)*17+(int)(x+8)];
}
void nav_overlay(Editor *e) {
    Arena scratch;
    if(!arena_init(&scratch,65536)) return;
    NavSettings config={{-8,0,-8},16,16,1,-1,.8f};
    NavMesh *nav=nav_build(&scratch,config,elevation,e->doc);
    for(unsigned i=0;nav && i<OBJECTS;i++) if(e->doc->items[i].mask && e->doc->items[i].terrain) {
        for(int z=0;z<16;z++) for(int x=0;x<16;x++) {
            int k=z*17+x;
            Vec3 a=vertex(e,i,k),b=vertex(e,i,k+1),c=vertex(e,i,k+17),d=vertex(e,i,k+18);
            Vec3 ok={.2f,.94f,.7f},blocked={1,.25f,.2f};
            Vec3 first=nav_walkable(nav,(Vec3){x-7.75f,0,z-7.75f})?ok:blocked;
            Vec3 second=nav_walkable(nav,(Vec3){x-7.25f,0,z-7.25f})?ok:blocked;
            debug_line(e->scene.gpu,a,b,first);
            debug_line(e->scene.gpu,a,c,first);
            debug_line(e->scene.gpu,b,c,first);
            debug_line(e->scene.gpu,d,b,second);
            debug_line(e->scene.gpu,d,c,second);
        }
        break;
    }
    arena_free(&scratch);
}
void landscape_panel(Editor *e,Area a) {
    int x=a.x+12,y=a.y+10;
    button(e,(Area){x,y,128,26},L"+ Terrain",ADD_TERRAIN,0,false);
    button(e,(Area){x+136,y,92,26},L"NavMesh",SHOW_NAV,0,e->nav);
    if(!current(e) || !current(e)->terrain) {
        text_at(e,x,y+40,a.w-18,L"Select or create a terrain to sculpt.",DIM);
        return;
    }
    button(e,(Area){x,y+38,99,26},L"Sculpt",SCULPT,0,e->tool==SCULPT);
    for(int i=0;i<3;i++) {
        const wchar_t *names[]={L"1 m",L"2 m",L"3 m"};
        button(e,(Area){x+108+i*55,y+38,50,26},names[i],BRUSH,i+1,e->brush==(unsigned)i+1);
    }
    button(e,(Area){x,y+73,99,26},L"Flatten",RESET_LAND,0,false);
    text_at(e,x+110,y+74,a.w-130,L"Drag to raise   /   Shift + drag to lower",DIM);
}
