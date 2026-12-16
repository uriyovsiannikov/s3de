#include "foliage.h"

static unsigned scatter(Valley *v,Placement *items,bool tree) {
    int x=v->x,z=v->z;
    unsigned n=0,seed=v->seed+(tree?331:45);
    float spacing=tree?3.5f:.58f;
    int cells=tree?45:62;
    for(int i=-cells;i<=cells;i++) for(int j=-cells;j<=cells;j++) {
        int a=(int)floorf(x/spacing)+i,b=(int)floorf(z/spacing)+j;
        float k=valley_random(a,b,seed);
        if(k<(tree?.24f:.09f)) continue;
        float px=(a+valley_random(a,b,seed+1))*spacing;
        float pz=(b+valley_random(a,b,seed+2))*spacing;
        if(tree && pz<0 && fabsf(px)<17 && pz> -53) continue;
        if(fabsf(px-21)<11 && fabsf(pz-4)<8) continue;
        float h=alpine_height(px,pz,&v->seed);
        if(h<.45f || h>43-11*k) continue;
        Vec3 color=tree?(Vec3){.05f+.065f*k,.14f+.11f*k,.052f+.04f*k}:
                        (Vec3){.22f+.2f*k,.31f+.23f*k,.055f};
        float height=tree?3.1f+5*k:.27f+.39f*k;
        float patch=valley_random((int)floorf(px*.23f),(int)floorf(pz*.23f),seed+3);
        if(!tree) color=(Vec3){.118f+.16f*patch,.222f+.14f*k,.038f+.032f*patch};
        else color=vscale(color,.68f+.48f*patch);
        items[n++]=(Placement){{px,h-(tree?.85f:.085f),pz},height,color,valley_random(a,b,seed+4)*6.28f};
    }
    return n;
}
static void populate(void *context,unsigned index) {
    (void)index;
    Valley *v=context;
    v->trees=scatter(v,v->items,true);
    v->grass=scatter(v,v->items+v->trees,false);
}
static bool publish(Renderer *r,Placement *items,unsigned n,unsigned slot) {
    Shape shape={0};
    if(slot==0) fir(&shape); else tuft(&shape);
    if(!n) { population_clear(r,slot); return true; }
    return population_set(r,slot,shape.v,shape.count,shape.indices,shape.count,items,n) &&
           population_foliage(r,slot,true);
}
bool forest(Valley *v,Renderer *r,int x,int z) {
    if(v->foliage.thread) {
        if(!background_poll(&v->foliage)) return true;
    } else {
        if(v->x==x && v->z==z) return true;
        bool first=v->x==INT32_MAX;
        v->x=x;
        v->z=z;
        if(!first) return background_start(&v->foliage,populate,v);
        populate(v,0);
    }
    return publish(r,v->items,v->trees,0) && publish(r,v->items+v->trees,v->grass,1);
}
