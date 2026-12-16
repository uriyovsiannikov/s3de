#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include "harbor.h"
bool harbor_path(wchar_t *path,const wchar_t *name) {
    DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!n || n>=MAX_PATH) return false;
    wchar_t *leaf=wcsrchr(path,L'\\');
    if(!leaf) return false;
    size_t room=MAX_PATH-(++leaf-path);
    int size=swprintf(leaf,room,L"assets\\%ls",name);
    return size>0 && (size_t)size<room;
}
bool harbor_assets(Harbor *h) {
    wchar_t path[MAX_PATH];
    h->assets=resources_create(h->gpu,8,1024*1024);
    if(!h->assets || !harbor_path(path,L"demo.s3pak")) return false;
    resources_auto_budget(h->assets,16*1024*1024);
    h->light=resource_acquire(h->assets,ASSET_MESH,path,L"lantern.s3mesh");
    h->trees=TAKE(h->arena,Placement,PINE_COUNT);
    return h->trees && harbor_wood(h) && harbor_forest(h) &&
           resources_wait(h->assets,h->light,5000);
}
static float random01(unsigned *state) {
    *state=*state*1664525u+1013904223u;
    return (*state>>8)/16777216.f;
}
bool harbor_forest(Harbor *h) {
    wchar_t path[MAX_PATH];
    if(!harbor_path(path,L"pine.s3geo")) return false;
    geometry_close(h->stream);
    h->stream=NULL;
    h->streams.used=0;
    GlobalPoint base=regions_origin(h->land);
    unsigned seed=493,n=0;
    for(int z=-64;z<128;z++) for(int x=-64;x<128;x++) {
        double a=base.x+x*2+2*random01(&seed),b=base.z+z*2+2*random01(&seed);
        if(a>14 && a<44 && b>18 && b<60) continue;
        LandSample s=regions_sample(h->land,a,b);
        if(s.height<2 || s.road>.08f || random01(&seed)>.145f) continue;
        float size=.45f+random01(&seed)*.88f,shade=.5f+.65f*random01(&seed);
        Vec3 pos=regions_local(h->land,(GlobalPoint){a,s.height-.75,b});
        h->trees[n++]=(Placement){pos,size,vscale((Vec3){.043f,.211f,.141f},shade),6.28f*random01(&seed)};
        if(n==PINE_COUNT) goto ready;
    }
ready:
    population_clear(h->gpu,0);
    h->levels=0;
    h->stream=geometry_open(&h->streams,path,h->trees,n,10);
    Vec3 origin=regions_local(h->land,(GlobalPoint){22,1,22});
    h->bounces=5;
    h->grid=probes_create(&h->streams,(ProbeGrid){origin,4,5,4,8});
    return h->stream && h->grid;
}
void harbor_destroy(Harbor *h) {
    geometry_close(h->stream);
    if(h->land) regions_clear(h->land,h->gpu,h->world);
    if(h->assets) {
        resource_release(h->assets,h->light);
        resources_destroy(h->assets);
    }
}
