#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include "scene.h"
#include "watch.h"
#include "flight.h"

static bool asset_path(wchar_t path[MAX_PATH],const wchar_t *name) {
    DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!n || n>=MAX_PATH) return false;
    wchar_t *leaf=wcsrchr(path,L'\\');
    if(!leaf) return false;
    size_t space=MAX_PATH-(size_t)(++leaf-path);
    int written=swprintf(leaf,space,L"assets\\%ls",name);
    return written>0 && (size_t)written<space;
}
static HANDLE watch=INVALID_HANDLE_VALUE;
static Resources *manager;
static Resource lantern,paving;

void demo_unload(void) {
    flight_free();
    resource_release(manager,lantern);
    resource_release(manager,paving);
    resources_destroy(manager);
    manager=NULL;
    if(watch!=INVALID_HANDLE_VALUE) FindCloseChangeNotification(watch);
    watch=INVALID_HANDLE_VALUE;
}
void demo_refresh(Renderer *r) {
    static ULONGLONG next;
    ULONGLONG now=GetTickCount64();
    bool poll=!project_mounted() && now>=next;
    if(poll) {
        next=now+750;
        if(shader_change(watch)) renderer_reload_shaders(r);
    }
    resources_pump(manager,poll);
}
bool demo_assets(Renderer *r,World *w,const unsigned ids[LAMPS],unsigned floor_id) {
    wchar_t path[MAX_PATH];
    if(!project_mounted()) watch=watch_shaders();
    manager=resources_create(r,16,1024*1024);
    if(!manager || !asset_path(path,L"lantern.s3mesh")) return false;
    resources_auto_budget(manager,64*1024*1024);
    bool packed=project_mounted() || GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES;
    if(packed && !asset_path(path,L"demo.s3pak")) return false;
    lantern=resource_acquire(manager,ASSET_MESH,path,packed?L"lantern.s3mesh":NULL);
    if(!packed && !asset_path(path,L"paving.s3tex")) return false;
    paving=resource_acquire(manager,ASSET_TEXTURE,path,packed?L"paving.s3tex":NULL);
    if(!resources_wait(manager,lantern,10000) || !resources_wait(manager,paving,10000)) return false;
    unsigned id=resource_slot(manager,lantern),layer=resource_slot(manager,paving);
    if(!mesh_lod(r,id,0,6)) return false;
    for(unsigned i=0;i<LAMPS;i++) {
        w->mesh[ids[i]]=id;
        w->box[ids[i]].size=(Vec3){.32f,.58f,.32f};
        w->material[ids[i]].emission=2.2f;
    }
    w->material[floor_id]=(Material){layer,32,0};
    if(!asset_path(path,packed?L"demo.s3pak":L"moth.s3rig")) return false;
    return demo_surfaces(r,w,floor_id) && flight_init(r,w,path,packed);
}
