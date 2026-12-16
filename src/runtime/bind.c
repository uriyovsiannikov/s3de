#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/stage.h"
#include "s3de/project.h"
#include <wchar.h>
#include <string.h>

void release_slot(Renderer *,bool,unsigned);
typedef struct { wchar_t file[260]; Resource handle; unsigned id; bool texture; FILETIME stamp; } Entry;
static FILETIME timestamp(const wchar_t *file) {
    WIN32_FILE_ATTRIBUTE_DATA data;
    if(GetFileAttributesExW(file,GetFileExInfoStandard,&data)) return data.ftLastWriteTime;
    return (FILETIME){0};
}
struct Library {
    unsigned count;
    Entry entries[512];
    Resources *manager;
    unsigned layers[OBJECTS],sources[OBJECTS];
    MaterialDetail details[OBJECTS];
};
static struct Library *library(Stage *s) {
    if(!s->library) {
        s->library=TAKE(s->arena,struct Library,1);
        if(s->library) memset(s->library,0,sizeof(*s->library));
    }
    return s->library;
}
void stage_clear(Stage *s) {
    if(!s->library) return;
    for(unsigned i=0;i<s->library->count;i++) {
        Entry *item=s->library->entries+i;
        resource_release(s->library->manager,item->handle);
    }
    for(unsigned i=0;i<OBJECTS;i++) if(s->library->layers[i])
        release_slot(s->gpu,false,s->library->layers[i]);
    resources_destroy(s->library->manager);
    memset(s->library,0,sizeof(*s->library));
}
unsigned stage_mesh(Stage *s,const wchar_t *file,bool texture) {
    if(!*file) return 0;
    wchar_t path[260];
    if(!resource_path(path,s->root,file)) return UINT32_MAX;
    struct Library *lib=library(s);
    if(!lib) return UINT32_MAX;
    for(unsigned i=0;i<lib->count;i++)
        if(lib->entries[i].texture==texture && !_wcsicmp(lib->entries[i].file,path)) return lib->entries[i].id;
    if(lib->count>=512) return UINT32_MAX;
    if(!lib->manager) lib->manager=resources_create(s->gpu,512,project_mounted()?65536:32*1024*1024);
    if(!lib->manager) return UINT32_MAX;
    Resource h=resource_acquire(lib->manager,texture?ASSET_TEXTURE:ASSET_MESH,path,NULL);
    if(!resources_wait(lib->manager,h,15000)) {
        resource_release(lib->manager,h);
        return UINT32_MAX;
    }
    unsigned id=resource_slot(lib->manager,h);
    Entry *item=lib->entries+lib->count++;
    wcscpy(item->file,path);
    item->handle=h;
    item->id=id;
    item->texture=texture;
    item->stamp=timestamp(path);
    return id;
}
unsigned stage_revision(Stage *s,unsigned id,bool texture) {
    struct Library *lib=s->library;
    if(lib) for(unsigned i=0;i<lib->count;i++) {
        Entry *entry=lib->entries+i;
        if(entry->id==id && entry->texture==texture) return resource_revision(lib->manager,entry->handle);
    }
    return 0;
}
bool stage_reload(Stage *s) {
    struct Library *lib=s->library;
    if(!lib) return true;
    bool ok=true;
    for(unsigned i=0;i<lib->count;i++) {
        Entry *entry=lib->entries+i;
        FILETIME stamp=timestamp(entry->file);
        if(!CompareFileTime(&stamp,&entry->stamp)) continue;
        if(!resource_refresh(lib->manager,entry->handle,15000)) { ok=false; continue; }
        entry->stamp=stamp;
        if(entry->texture) for(unsigned j=0;j<OBJECTS;j++)
            if(lib->sources[j]==entry->id) lib->sources[j]=UINT32_MAX;
    }
    return ok;
}
bool stage_bind(Stage *s,const Object *o,unsigned k) {
    if(!(o->mask&BOX)) return true;
    unsigned mesh=o->terrain?s->terrain_mesh:stage_mesh(s,o->model,false);
    unsigned tex=stage_mesh(s,o->texture,true);
    if(mesh>=MAX_MESHES || tex>=MAX_TEXTURES) return false;
    MaterialDetail zero={0};
    if(memcmp(&o->detail,&zero,sizeof(zero))) {
        struct Library *lib=library(s);
        if(!lib) return false;
        if(!lib->layers[k] || lib->sources[k]!=tex) {
            if(!lib->layers[k]) {
                uint32_t pixels[TEX_SIZE*TEX_SIZE]={0};
                unsigned layer=texture_upload(s->gpu,pixels);
                if(layer>=MAX_TEXTURES) return false;
                lib->layers[k]=layer;
            }
            if(!texture_copy(s->gpu,lib->layers[k],tex)) return false;
            lib->sources[k]=tex;
        }
        tex=lib->layers[k];
        if(memcmp(lib->details+k,&o->detail,sizeof(zero))) {
            if(!material_detail(s->gpu,tex,o->detail)) return false;
            lib->details[k]=o->detail;
        }
    }
    s->world->mesh[k]=mesh;
    s->world->material[k].texture=tex;
    return true;
}
