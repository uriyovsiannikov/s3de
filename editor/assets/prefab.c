#include "assets.h"
#include <string.h>

static bool belongs(const Document *d,unsigned i,unsigned root) {
    if(!d->items[i].mask) return false;
    for(;i<OBJECTS;i=d->items[i].parent) if(i==root) return true;
    return false;
}
static bool store(Editor *e,Document *d,const wchar_t *path) {
    unsigned root=e->primary;
    memset(d,0,sizeof(*d));
    d->sun=e->doc->sun;
    for(unsigned i=0;i<OBJECTS;i++) if(belongs(e->doc,i,root)) {
        d->items[i]=e->doc->items[i];
        d->items[i].source=0;
        if(d->items[i].terrain) return false;
    }
    d->items[root].parent=NO_ID;
    return stage_write(path,d);
}
static bool insert(Editor *e,Document *source,const wchar_t *name,bool replace) {
    unsigned root=NO_ID,map[OBJECTS]={0};
    for(unsigned i=0;i<OBJECTS;i++) if(source->items[i].mask && source->items[i].parent==NO_ID) {
        if(root!=NO_ID) return false;
        root=i;
    }
    if(root==NO_ID) return false;
    Document *d=e->doc;
    unsigned parent=NO_ID;
    Transform transform=source->items[root].transform;
    if(replace) {
        parent=current(e)->parent;
        transform=current(e)->transform;
        bool remove[OBJECTS];
        for(unsigned i=0;i<OBJECTS;i++) remove[i]=belongs(d,i,e->primary);
        for(unsigned i=0;i<OBJECTS;i++) if(remove[i]) {
            d->items[i]=(Object){0};
            *d->items[i].prefab=0;
        }
    } else transform.position=vadd(e->camera.position,vscale(rotate3(orientation(e->camera),(Vec3){0,0,1}),10));
    unsigned next=0;
    for(unsigned i=0;i<OBJECTS;i++) if(source->items[i].mask) {
        while(next<OBJECTS && d->items[next].mask) next++;
        if(next==NO_ID) { restore(e); return false; }
        map[i]=next++;
    }
    for(unsigned i=0;i<OBJECTS;i++) if(source->items[i].mask) {
        Object *o=d->items+map[i];
        *o=source->items[i];
        o->parent=i==root?parent:map[o->parent];
    }
    d->items[map[root]].transform=transform;
    wcscpy(d->items[map[root]].prefab,name);
    if(!sync_scene(e)) { restore(e); return false; }
    select_item(e,map[root],false);
    e->collapsed[e->primary]=true;
    return true;
}
void prefab(Editor *e,int cmd,const wchar_t *asset) {
    if(e->running || (!asset && !current(e))) return;
    if(cmd==UNLINK_PREFAB) { *e->doc->items[e->primary].prefab=0; checkpoint(e); return; }
    wchar_t file[260],name[80];
    wcscpy(name,asset?asset:e->doc->items[e->primary].prefab);
    if(cmd==MAKE_PREFAB) {
        for(int i=1;i<=9999;i++) {
            swprintf(name,80,L"Prefab-%04d.s3prefab",i);
            if(!resource_path(file,e->scene.root,name)) return;
            if(GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES) break;
            if(i==9999) return;
        }
    }
    if(!*name || !resource_path(file,e->scene.root,name)) { notice(e,L"Select a linked prefab root"); return; }
    Arena scratch;
    if(!arena_init(&scratch,sizeof(Document))) return;
    Document *d=TAKE(&scratch,Document,1);
    bool write=cmd==MAKE_PREFAB || cmd==APPLY_PREFAB;
    bool ok=write?store(e,d,file):stage_read(file,d) && insert(e,d,name,cmd==REVERT_PREFAB);
    arena_free(&scratch);
    if(!ok) { notice(e,L"Prefab failed. Check resources, object limit and terrain."); return; }
    if(write) wcscpy(e->doc->items[e->primary].prefab,name);
    checkpoint(e);
    refresh_files(e);
    notice(e,write?L"Prefab saved":L"Prefab loaded");
}
