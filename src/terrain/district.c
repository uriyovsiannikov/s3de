#include "regions.h"
static void generate(Regions *r,DistrictData *d,double x,double z) {
    d->reuse=-1;
    if(r->resident && !r->dirty) for(int i=0;i<WINDOW;i++)
        if(r->live[i].x==x && r->live[i].z==z) { d->reuse=i; return; }
    d->count=0;
    for(int j=0;j<DISTRICT_ROW;j++) for(int i=0;i<DISTRICT_ROW;i++) {
        double a=x+i*4,b=z+j*4;
        LandSample s=regions_sample(r,a,b);
        float dx=regions_sample(r,a-2,b).height-regions_sample(r,a+2,b).height;
        float dz=regions_sample(r,a,b-2).height-regions_sample(r,a,b+2).height;
        Vec3 pos={i*4-64,s.height,j*4-64};
        d->vertices[j*DISTRICT_ROW+i]=(MeshVertex){pos,unit3((Vec3){dx,4,dz}),s.moisture,s.road};
    }
    if(fabs(remainder(x/128+3*z/128+r->land.seed,4))>.1) return;
    for(int i=0;i<HOMES;i++) {
        double a=x+36+(i%3)*26;
        double b=z+64+18*sin(a*.02-r->land.seed*.037)+(i<3?-12:12);
        LandSample s=regions_sample(r,a,b);
        if(s.river<.12f) d->houses[d->count++]=(Vec3){(float)(a-x),s.height+1,(float)(b-z)};
    }
}
void districts_generate(void *context,unsigned unused) {
    (void)unused;
    Regions *r=context;
    for(int j=0;j<CELLS;j++) for(int i=0;i<CELLS;i++) {
        unsigned a=j*DISTRICT_ROW+i;
        unsigned *q=r->indices+(j*CELLS+i)*6;
        q[0]=a; q[1]=a+DISTRICT_ROW; q[2]=a+1;
        q[3]=a+DISTRICT_ROW; q[4]=a+DISTRICT_ROW+1; q[5]=a+1;
    }
    for(int i=0;i<WINDOW;i++)
        generate(r,r->pending+i,r->target.x+(i%3-1)*128,r->target.z+(i/3-1)*128);
}
