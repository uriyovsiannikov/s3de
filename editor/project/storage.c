#include "project.h"
#include <string.h>

bool dependencies(Editor *,const Document *,const wchar_t *,bool);
static bool initial(Project *p,const wchar_t *root,const wchar_t *path) {
    wchar_t file[260];
    const wchar_t *leaf=wcsrchr(path,L'\\');
    if(!leaf) return false;
    wchar_t stem[56]={0};
    wcsncpy(stem,leaf+1,55);
    wchar_t *ext=wcsrchr(stem,L'.');
    if(ext) *ext=0;
    for(int i=0;i<10000;i++) {
        if(i) swprintf(p->maps[0],80,L"%ls-%d.s3scene",stem,i);
        else swprintf(p->maps[0],80,L"%ls.s3scene",stem);
        if(!map_path(file,root,p->maps[0])) return false;
        if(GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES) { p->count=1; p->startup=0; return true; }
    }
    return false;
}
static bool store_maps(Editor *e,const wchar_t *root,Project *p,Document *scratch,bool *native,bool same) {
    bool game=native!=NULL;
    for(unsigned i=0;i<p->count;i++) {
        wchar_t src[260],dst[260];
        if(!map_path(dst,root,p->maps[i])) return false;
        if(i!=e->active_map && same) continue;
        if(!same && GetFileAttributesW(dst)!=INVALID_FILE_ATTRIBUTES) return false;
        const Document *d=e->doc;
        if(i!=e->active_map) {
            if(!map_path(src,e->scene.root,p->maps[i]) || !stage_read(src,scratch)) return false;
            d=scratch;
        }
        if(game && d->generator) *native=true;
        if(game && !runtime_assets(e,d->generator,root)) return false;
        if(!game && !dependencies(e,d,root,true)) return false;
        if(game) {
            if(d!=scratch) memcpy(scratch,d,sizeof(*d));
            if(!cook_scene(e,scratch,root)) return false;
            for(unsigned k=0;k<OBJECTS;k++) *scratch->items[k].prefab=0;
            d=scratch;
        }
        if(!stage_write(dst,d)) return false;
    }
    return true;
}
bool write_project(Editor *e,const wchar_t *path,bool *native) {
    if(native) *native=false;
    Project p=e->project;
    wchar_t root[260];
    if(!file_root(root,path) || !project_dirs(root)) return false;
    bool same=p.count && !_wcsicmp(root,e->scene.root);
    if(same && _wcsicmp(path,e->file) && p.count>1) {
        notice(e,L"Save multi-scene projects in a separate directory");
        return false;
    }
    if(!p.count || (same && _wcsicmp(path,e->file))) {
        if(!initial(&p,root,path)) return false;
    }
    Arena a;
    if(!arena_init(&a,sizeof(Document))) return false;
    bool ok=store_maps(e,root,&p,TAKE(&a,Document,1),native,same) && manifest_write(path,&p);
    arena_free(&a);
    if(!ok || native) return ok;
    e->project=p;
    if(path!=e->file) wcscpy(e->file,path);
    if(_wcsicmp(e->scene.root,root)) {
        stage_clear(&e->scene);
        wcscpy(e->scene.root,root);
        if(!sync_scene(e)) return false;
    }
    e->dirty=false;
    refresh_files(e);
    remember_project(e);
    notice(e,L"Project saved");
    return true;
}
bool project_save(Editor *e,const wchar_t *path) { return write_project(e,path,NULL); }
