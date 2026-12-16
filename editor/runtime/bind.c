#include "document.h"
#include <wchar.h>
#include <string.h>

void release_slot(Renderer *,bool,unsigned);
typedef struct { wchar_t file[260]; unsigned id; bool texture; } Entry;
struct Library {
    unsigned count;
    Entry entries[512];
    unsigned layers[OBJECTS],sources[OBJECTS];
    MaterialDetail details[OBJECTS];
};
void release_slot(Renderer *,bool,unsigned);
bool texture_replace(Renderer *,unsigned,const uint32_t *);
bool decode_image(const wchar_t *,uint32_t *);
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
        release_slot(s->gpu,!item->texture,item->id);
    }
    for(unsigned i=0;i<OBJECTS;i++) if(s->library->layers[i])
        release_slot(s->gpu,false,s->library->layers[i]);
    memset(s->library,0,sizeof(*s->library));
}
unsigned stage_mesh(Stage *s,const wchar_t *file,bool texture) {
    if(!*file) return 0;
    wchar_t path[260];
    if(!file_join(path,s->root,file)) return UINT32_MAX;
    struct Library *lib=library(s);
    if(!lib) return UINT32_MAX;
    for(unsigned i=0;i<lib->count;i++)
        if(lib->entries[i].texture==texture && !_wcsicmp(lib->entries[i].file,path)) return lib->entries[i].id;
    const wchar_t *ext=wcsrchr(file,L'.');
    if(!ext || lib->count>=512) return UINT32_MAX;
    unsigned id;
    if(texture) id=!_wcsicmp(ext,L".s3tex")?texture_load_binary(s->gpu,path):texture_load(s->gpu,path);
    else if(!_wcsicmp(ext,L".s3mesh")) id=mesh_load_binary(s->gpu,path);
    else {
        Arena scratch;
        if(!arena_init(&scratch,32*1024*1024)) return UINT32_MAX;
        id=!_wcsicmp(ext,L".obj")?mesh_load_obj(s->gpu,&scratch,path):mesh_load_gltf(s->gpu,&scratch,path,0);
        arena_free(&scratch);
    }
    if(id>=(texture?MAX_TEXTURES:MAX_MESHES)) return UINT32_MAX;
    Entry *item=lib->entries+lib->count++;
    wcscpy(item->file,path);
    item->id=id;
    item->texture=texture;
    return id;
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
            uint32_t pixels[TEX_SIZE*TEX_SIZE];
            memset(pixels,255,sizeof(pixels));
            if(tex) {
                wchar_t path[260];
                if(!file_join(path,s->root,o->texture) || !decode_image(path,pixels)) return false;
            }
            if(lib->layers[k]) texture_replace(s->gpu,lib->layers[k],pixels);
            else {
                unsigned layer=texture_upload(s->gpu,pixels);
                if(layer>=MAX_TEXTURES) return false;
                lib->layers[k]=layer;
            }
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
