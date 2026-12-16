#include "assets.h"
#include "../ui/ui.h"
#include <string.h>
static unsigned kind(const wchar_t *s) {
    const wchar_t *ext=wcsrchr(s,L'.');
    if(!ext) return 0;
#define IS(suffix) (!_wcsicmp(ext,L##suffix))
    if(IS(".obj") || IS(".gltf") || IS(".glb") || IS(".s3mesh")) return MODEL_FILE;
    if(IS(".bmp") || IS(".png") || IS(".jpg") || IS(".jpeg") || IS(".s3tex")) return IMAGE_FILE;
    if(IS(".s3mat") || IS(".s3surface")) return MATERIAL_FILE;
    if(IS(".wav")) return AUDIO_FILE;
    if(IS(".s3s")) return SCRIPT_FILE;
    if(IS(".s3prefab")) return PREFAB_FILE;
    if(IS(".s3project") || IS(".s3scene")) return SCENE_FILE;
    return 0;
#undef IS
}
static uint64_t scan(Editor *e,bool update) {
    wchar_t search[260];
    unsigned n=0;
    uint64_t h=1;
    if(!*e->scene.root) return 0;
    const wchar_t *dirs[]={L"",L"Scenes",L"Assets\\Models",L"Assets\\Textures",
        L"Assets\\Audio",L"Assets\\Materials",L"Assets\\Prefabs",L"Scripts"};
    for(unsigned i=0;i<sizeof(dirs)/sizeof(*dirs) && n<FILES_MAX;i++) {
    wchar_t folder[260];
    if(!file_join(folder,e->scene.root,dirs[i]) || !file_join(search,folder,L"*")) continue;
    WIN32_FIND_DATAW f;
    HANDLE files=FindFirstFileW(search,&f);
    if(files==INVALID_HANDLE_VALUE) continue;
    do {
        unsigned type=kind(f.cFileName);
        if(i && _wcsicmp(resource_dir(f.cFileName),dirs[i])) continue;
        if(!type || wcslen(f.cFileName)>=80 || (f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) continue;
        h=(h^f.ftLastWriteTime.dwHighDateTime^f.nFileSizeLow)*1099511628211ull;
        h=(h^f.ftLastWriteTime.dwLowDateTime)*1099511628211ull;
        for(const wchar_t *s=f.cFileName;*s;s++) h=(h^*s)*1099511628211ull;
        if(update) {
            wcscpy(e->files[n].name,f.cFileName);
            e->files[n].kind=type;
            e->files[n].decoded=0;
        }
        n++;
    } while(n<FILES_MAX && FindNextFileW(files,&f));
    FindClose(files);
    }
    if(update) e->file_count=n;
    return h;
}
void refresh_files(Editor *e) {
    e->file_count=0; e->asset=-1;
    e->previewing=false;
    e->asset_stamp=scan(e,true);
}
void asset_poll(Editor *e) {
    if(!e->running && !e->drag && !e->input && scan(e,false)!=e->asset_stamp) action(e,REFRESH,0);
}
void import_file(Editor *e,const wchar_t *path) {
    if(e->running) return;
    const wchar_t *name=wcsrchr(path,L'\\');
    wchar_t out[260];
    if(!name || !kind(++name) || wcslen(name)>=80 || !resource_target(out,e->scene.root,name)) {
        notice(e,L"Unsupported asset or file name too long");
        return;
    }
    if(kind(name)==SCENE_FILE) {
        if(confirm_discard(e) && !project_load(e,path)) notice(e,L"Could not open project");
        return;
    }
    if(_wcsicmp(path,out) && !CopyFileW(path,out,TRUE)) { notice(e,L"Import failed or file already exists"); return; }
    refresh_files(e);
    set_tab(e,PROJECT);
    notice(e,L"Asset imported");
}
void attach_asset(Editor *e,int index) {
    if(index<0 || index>=e->file_count || e->running) return;
    AssetFile *item=e->files+index;
    wchar_t path[260];
    if(!resource_path(path,e->scene.root,item->name)) return;
    e->previewing=false;
    if(item->kind==AUDIO_FILE) { notice(e,L"Play this WAV with the sound instruction in a script"); return; }
    if(item->kind==PREFAB_FILE) { prefab(e,SPAWN_PREFAB,item->name); return; }
    if(item->kind==SCENE_FILE) {
        if(confirm_discard(e) && !project_load(e,path)) notice(e,L"Project load failed");
        return;
    }
    if(!current(e) && item->kind==MODEL_FILE) edit_objects(e,ADD_BOX,0);
    Object *o=current(e);
    if(!o) { notice(e,L"Select an object first"); return; }
    if(item->kind==MODEL_FILE) {
        wcscpy(o->model,item->name); o->terrain=0; o->mask|=BOX;
    } else if(item->kind==IMAGE_FILE) {
        wcscpy(o->texture,item->name); o->mask|=BOX;
    } else if(item->kind==SCRIPT_FILE) {
        wcscpy(o->script,item->name); script_open(e,item->name);
    } else if(item->kind==MATERIAL_FILE) {
        if(!preset_load(path,o)) { notice(e,L"Material load failed"); return; }
        set_tab(e,MATERIALS);
    }
    checkpoint(e);
}
