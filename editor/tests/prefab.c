#include "../assets/assets.h"

static unsigned children(Editor *e) {
    unsigned n=0;
    for(int i=0;i<OBJECTS;i++) if(e->doc->items[i].mask && e->doc->items[i].parent==e->primary) n++;
    return n;
}
bool test_prefab(Editor *e) {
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
    return *e->doc->prefab[e->primary]!=0;
}
