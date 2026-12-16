#include "../assets/assets.h"

static unsigned children(Editor *e) {
    unsigned n=0;
    for(int i=0;i<OBJECTS;i++) if(e->doc->items[i].mask && e->doc->items[i].parent==e->primary) n++;
    return n;
}
bool test_prefab(Editor *e) {
    wchar_t file[260];
    if(!file_join(file,e->scene.root,L"legacy.s3project") ||
       !save_write(file,0x53335002,e->doc,offsetof(Document,prefab)) ||
       !stage_read(file,e->doc) || *e->doc->prefab[2]) return false;
    select_item(e,2,false);
    unsigned n=children(e);
    action(e,MAKE_PREFAB,0);
    if(!n || !*e->doc->prefab[2]) return false;
    prefab(e,SPAWN_PREFAB,e->doc->prefab[2]);
    if(e->primary==2 || children(e)!=n) return false;
    wcscpy(current(e)->name,L"Override");
    checkpoint(e);
    action(e,APPLY_PREFAB,0);
    select_item(e,2,false);
    Vec3 at=current(e)->transform.position;
    action(e,REVERT_PREFAB,0);
    if(wcscmp(current(e)->name,L"Override") || children(e)!=n || current(e)->transform.position.x!=at.x) return false;
    action(e,UNLINK_PREFAB,0);
    if(*e->doc->prefab[e->primary]) return false;
    action(e,UNDO,0);
    unsigned id=e->primary;
    if(!file_join(file,e->scene.root,L"linked.s3project") || !project_save(e,file) ||
       !project_load(e,file) || !*e->doc->prefab[id]) return false;
    select_item(e,id,false);
    return children(e)==n;
}
