#include "regions.h"
#include "s3de/saves.h"

Regions *regions_create(Arena *a,unsigned seed) {
    if(!a) return NULL;
    Regions *r=TAKE(a,Regions,1);
    if(r) *r=(Regions){.land.seed=seed,.dirty=true};
    return r;
}
static float curve(double distance,double width) {
    float x=(float)fmax(0,1-fabs(distance)/width);
    return x*x*(3-2*x);
}
LandSample regions_sample(const Regions *r,double x,double z) {
    if(!r || !isfinite(x) || !isfinite(z)) return (LandSample){0};
    double t=r->land.seed*.037;
    double wet=.5+.25*sin(x*.006+t)+.25*cos(z*.009-t);
    double hills=9+5*sin(x*.017+t)*cos(z*.021)+2*cos(x*.055-z*.04);
    double bed=remainder(x-52*sin(z*.013+t)-16*cos(z*.036),512);
    float river=curve(bed,24);
    float road=curve(remainder(z-18*sin(x*.02-t)-64,128),7);
    double h=hills*(1-river)-3*river;
    h+=road*(6-h)*.38*(1-river);
    for(unsigned i=0;i<r->land.count;i++) {
        LandEdit e=r->land.edits[i];
        double dx=x-e.x,dz=z-e.z;
        if(fabs(dx)<e.radius && fabs(dz)<e.radius)
            h+=e.delta*curve(sqrt(dx*dx+dz*dz),e.radius);
    }
    return (LandSample){(float)h,river,road,(float)wet};
}
static bool valid_edit(LandEdit e) {
    return fabs(e.x)<=1e12 && fabs(e.z)<=1e12 && e.radius>0 && e.radius<=10000 && fabsf(e.delta)<=1000;
}
bool regions_edit(Regions *r,LandEdit e) {
    if(!r || r->worker.thread || r->land.count==EDIT_LIMIT || !valid_edit(e)) return false;
    r->land.edits[r->land.count++]=e;
    r->dirty=true;
    return true;
}
bool regions_save(const Regions *r,const wchar_t *path) {
    return r && save_write(path,0x524701,&r->land,sizeof(Land));
}
bool regions_load(Regions *r,const wchar_t *path) {
    Land land;
    if(!r || r->worker.thread || !save_read(path,0x524701,&land,sizeof(land)) ||
       land.count>EDIT_LIMIT) return false;
    for(unsigned i=0;i<land.count;i++) if(!valid_edit(land.edits[i])) return false;
    r->land=land;
    r->dirty=true;
    return true;
}
