#include "life.h"

static Entity part(World *w,Figure *f,Entity parent,Vec3 p,Vec3 half,Vec3 color) {
    Entity e=spawn(w,p);
    if(!alive(w,e) || !set_parent(w,e,parent)) { f->root=ENTITY_NONE; return ENTITY_NONE; }
    w->mask[e.id]|=BOX;
    w->box[e.id]=(Box){half,0,color};
    f->parts[f->count++]=e;
    return e;
}
bool figure_build(World *w,Figure *f,bool deer) {
    *f=(Figure){.root=spawn(w,(Vec3){0})};
    Entity root=f->root;
    if(!alive(w,root)) return false;
    Vec3 coat=deer?(Vec3){.63f,.245f,.065f}:(Vec3){.035f,.25f,.31f};
    Vec3 boots={.065f,.037f,.024f},cream={.95f,.71f,.44f},orange={.95f,.21f,.025f};
    if(deer) {
        part(w,f,root,(Vec3){0,.77f,0},(Vec3){.185f,.21f,.46f},coat);
        part(w,f,root,(Vec3){0,.86f,-.5f},(Vec3){.095f,.095f,.07f},cream);
        part(w,f,root,(Vec3){0,1.055f,.38f},(Vec3){.125f,.23f,.13f},coat);
        f->head=part(w,f,root,(Vec3){0,1.32f,.46f},(Vec3){.135f,.14f,.155f},coat);
        part(w,f,f->head,(Vec3){0,-.045f,.19f},(Vec3){.094f,.08f,.1f},cream);
        part(w,f,f->head,(Vec3){0,-.025f,.30f},(Vec3){.07f,.05f,.026f},boots);
        for(int s=-1;s<=1;s+=2) {
            part(w,f,f->head,(Vec3){s*.155f,.18f,0},(Vec3){.05f,.11f,.039f},coat);
            part(w,f,f->head,(Vec3){s*.136f,.035f,.084f},(Vec3){.02f,.026f,.034f},boots);
        }
    } else {
        part(w,f,root,(Vec3){0,1.08f,0},(Vec3){.24f,.315f,.145f},coat);
        part(w,f,root,(Vec3){0,1.13f,-.19f},(Vec3){.2f,.25f,.106f},orange);
        part(w,f,root,(Vec3){0,1.22f,-.3f},(Vec3){.2f,.034f,.015f},cream);
        f->head=part(w,f,root,(Vec3){0,1.56f,0},(Vec3){.16f,.17f,.15f},cream);
        part(w,f,f->head,(Vec3){0,.1f,0},(Vec3){.18f,.09f,.175f},orange);
        part(w,f,f->head,(Vec3){0,.038f,.17f},(Vec3){.18f,.018f,.08f},orange);
        part(w,f,f->head,(Vec3){0,-.12f,0},(Vec3){.19f,.065f,.175f},boots);
    }
    for(unsigned i=0;i<4;i++) {
        float s=i%2?1:-1;
        bool arm=!deer && i>=2;
        Vec3 p=deer?(Vec3){s*.125f,.32f,i<2?.33f:-.33f}:
                    (Vec3){s*(arm?.31f:.13f),arm?1.047f:.415f,0};
        Vec3 half=deer?(Vec3){.052f,.289f,.06f}:(Vec3){.085f,arm?.315f:.37f,.09f};
        f->limbs[i]=part(w,f,root,p,half,arm?coat:deer?coat:(Vec3){.09f,.12f,.16f});
        half.y=.064f;
        part(w,f,f->limbs[i],(Vec3){0,deer?-.265f:arm?-.31f:-.35f,.024f},half,arm?cream:boots);
    }
    return alive(w,f->root);
}
void figure_show(World *w,Figure *f,bool visible) {
    for(unsigned i=0;i<f->count;i++) w->mask[f->parts[i].id]=POSITION|(visible?BOX:0);
}
void figure_walk(World *w,Figure *f,float speed,float dt) {
    f->phase+=dt*speed*3.4f;
    float angle=fminf(.53f,speed*.18f)*sinf(f->phase);
    for(unsigned i=0;i<4;i++) {
        unsigned id=f->limbs[i].id;
        float a=(i==1 || i==2)?-angle:angle;
        w->local[id].rotation=axis_angle((Vec3){1,0,0},a);
    }
}
