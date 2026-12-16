#include "alpine.h"

typedef struct { MeshVertex v[192]; unsigned indices[192],count; } Shape;
static void triangle(Shape *s,Vec3 a,Vec3 b,Vec3 c,float shade) {
    Vec3 n=unit3(cross3(vadd(b,vscale(a,-1)),vadd(c,vscale(a,-1))));
    Vec3 pts[]={a,b,c};
    for(unsigned i=0;i<3;i++) {
        unsigned j=s->count++;
        s->v[j]=(MeshVertex){pts[i],n,shade,.17f*pts[i].y*pts[i].y};
        s->indices[j]=j;
    }
}
static void fir(Shape *s) {
    for(unsigned layer=0;layer<5;layer++) {
        float y=layer?.13f*layer:0,r=layer?.245f-.032f*layer:.042f;
        for(unsigned j=0;j<6;j++) {
            float a=j*1.04719755f+layer*.51f,b=a+1.04719755f;
            Vec3 l={cosf(a)*r,y,sinf(a)*r},h={cosf(b)*r,y,sinf(b)*r};
            triangle(s,l,(Vec3){0,y+(layer?.48f:.91f),0},h,layer?.51f+.13f*layer:.29f);
        }
    }
}
static void tuft(Shape *s) {
    for(int i=0;i<3;i++) {
        float x=.19f*cosf(i*2.1f),z=.19f*sinf(i*2.1f);
        Vec3 a={-x,0,-z},b={x,0,z},tip={z,.7f+.15f*i,-x};
        triangle(s,a,b,tip,1);
        triangle(s,b,a,tip,1);
    }
}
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
        float height=tree?3.1f+5*k:.34f+.47f*k;
        items[n++]=(Placement){{px,h-(tree?.85f:.085f),pz},height,color,k*6.28f};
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
