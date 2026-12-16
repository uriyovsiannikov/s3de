#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include "scene.h"

static bool asset_path(wchar_t path[MAX_PATH],const wchar_t *name) {
    DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!n || n>=MAX_PATH) return false;
    wchar_t *leaf=wcsrchr(path,L'\\');
    if(!leaf) return false;
    size_t space=MAX_PATH-(size_t)(++leaf-path);
    int written=swprintf(leaf,space,L"assets\\%ls",name);
    return written>0 && (size_t)written<space;
}
bool demo_assets(Renderer *r,World *w,const unsigned ids[LAMPS],unsigned floor_id) {
    wchar_t path[MAX_PATH];
    Arena scratch;
    if(!asset_path(path,L"lantern.obj") || !arena_init(&scratch,64*1024)) return false;
    unsigned id=mesh_load_obj(r,&scratch,path);
    arena_free(&scratch);
    if(id==MAX_MESHES) return false;
    if(!asset_path(path,L"paving.bmp")) return false;
    unsigned layer=texture_load(r,path);
    if(layer==MAX_TEXTURES) return false;
    for(unsigned i=0;i<LAMPS;i++) {
        w->mesh[ids[i]]=id;
        w->box[ids[i]].size=(Vec3){.32f,.58f,.32f};
        w->material[ids[i]].emission=.8f;
    }
    w->material[floor_id]=(Material){layer,32,0};
    return true;
}
