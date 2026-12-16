#include "build.h"
#include <stdint.h>

// Keep different source extensions distinct even when their stems match.
bool cook_one(Editor *e,const Profile *p,const wchar_t *root,wchar_t *name,unsigned kind) {
    if(!*name) return true;
    static const wchar_t *ext[]={L".s3mesh",L".s3tex",L".s3bc"};
    wchar_t src[260],dst[260],leaf[80];
    if(!resource_path(src,e->scene.root,name)) return false;
    if(kind==2 && !sound_dependencies(src,e->scene.root,root)) return false;
    if(kind>2 || (kind==2?!p->compile_scripts:(!p->packed && p->debug))) {
        return resource_target(dst,root,name) &&
            (CopyFileW(src,dst,TRUE) || GetLastError()==ERROR_FILE_EXISTS);
    }
    const wchar_t *suffix=wcsrchr(name,L'.');
    bool binary=suffix && !_wcsicmp(suffix,ext[kind]);
    uint64_t id=14695981039346656037ull;
    for(const wchar_t *p=name;*p;p++) id=(id^*p)*1099511628211ull;
    swprintf(leaf,80,L"%016llx%ls",(unsigned long long)id,ext[kind]);
    if(!resource_target(dst,root,leaf)) return false;
    if(GetFileAttributesW(dst)==INVALID_FILE_ATTRIBUTES) {
        bool ok=false;
        if(binary) ok=CopyFileW(src,dst,TRUE)!=0;
        else if(kind==2) ok=script_cook(src,dst,NULL);
        else if(kind==1) ok=pack_texture(src,dst);
        else {
            Arena a;
            if(!arena_init(&a,32*1024*1024)) return false;
            ok=pack_mesh(&a,src,dst);
            arena_free(&a);
        }
        if(!ok) return false;
    }
    wcscpy(name,leaf);
    return true;
}
bool cook_scene(Editor *e,const Profile *p,Document *d,const wchar_t *root) {
    for(unsigned i=0;i<OBJECTS;i++) {
        Object *o=d->items+i;
        if(!o->mask) continue;
        wchar_t source[80];
        wcscpy(source,o->script);
        if(!cook_one(e,p,root,o->model,0) || !cook_one(e,p,root,o->texture,1) ||
           !cook_one(e,p,root,o->script,2)) return false;
        if(p->symbols && *source) {
            wchar_t path[260];
            if(!file_join(path,root,L"Settings\\Scripts.tsv")) return false;
            FILE *f=_wfopen(path,L"ab");
            if(!f) return false;
            wchar_t line[300];
            int n=swprintf(line,300,L"%ls\t%u\t%ls\t%ls\n",source,i,o->name,o->script);
            bool ok=n>0 && fwrite(line,sizeof(wchar_t),n,f)==(unsigned)n;
            if(fclose(f) || !ok) return false;
        }
    }
    return true;
}
