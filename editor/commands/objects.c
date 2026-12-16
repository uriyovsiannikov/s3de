#include "../core/editor.h"
#include <string.h>
static unsigned vacant(Document *d) {
    for(unsigned i=0;i<OBJECTS;i++) if(!d->items[i].mask) return i;
    return NO_ID;
}
static void duplicate(Editor *e) {
    unsigned map[OBJECTS];
    bool copy[OBJECTS]={0};
    for(unsigned i=0;i<OBJECTS;i++) {
        map[i]=NO_ID;
        if(!e->doc->items[i].mask) continue;
        for(unsigned j=i;j<OBJECTS;j=e->doc->items[j].parent) if(e->selected[j]) { copy[i]=true; break; }
    }
    for(unsigned i=0;i<OBJECTS;i++) if(copy[i]) {
        unsigned id=map[i]=vacant(e->doc);
        if(id==NO_ID) { restore(e); notice(e,L"Object limit reached"); return; }
        e->doc->items[id]=e->doc->items[i];
        e->doc->items[id].source=0;
        }
    for(unsigned i=0;i<OBJECTS;i++) if(copy[i]) {
        Object *o=e->doc->items+map[i];
        if(o->parent<OBJECTS && copy[o->parent]) o->parent=map[o->parent];
        else o->transform.position.x+=1;
        if(e->selected[i]) { e->selected[i]=false; e->selected[map[i]]=true; }
    }
    e->primary=map[e->primary];
}
void edit_objects(Editor *e,int cmd,int arg) {
    Object *o=current(e);
    if(e->running) return;
    if(cmd==ADD_BOX || cmd==ADD_LIGHT || cmd==ADD_GROUP || cmd==ADD_TERRAIN || cmd==PASTE_OBJECT) {
        unsigned id=vacant(e->doc);
        if(id==NO_ID) { notice(e,L"Object limit reached"); return; }
        if(cmd==PASTE_OBJECT && !e->clipboard.mask) return;
        const wchar_t *name=cmd==ADD_LIGHT?L"Point light":cmd==ADD_GROUP?L"Group":cmd==ADD_TERRAIN?L"Terrain":L"Cube";
        Vec3 p=vadd(e->camera.position,vscale(rotate3(orientation(e->camera),(Vec3){0,0,1}),10));
        Object item=object_default(name,p);
        if(cmd==ADD_GROUP) item.mask=POSITION;
        if(cmd==ADD_LIGHT) { item.mask|=LIGHT; item.box.size=(Vec3){.13f,.13f,.13f}; item.material.emission=3; }
        if(cmd==ADD_TERRAIN) {
            item.terrain=1;
            item.transform.position=(Vec3){0,.32f,0};
            item.box.color=(Vec3){.17f,.44f,.24f};
        }
        if(cmd==PASTE_OBJECT) { item=e->clipboard; item.source=0; item.parent=NO_ID; item.transform.position.x+=1; }
        e->doc->items[id]=item;
        select_item(e,id,false);
        e->scroll[TREE]=0;
    } else if(!o) return;
    else if(cmd==COPY_OBJECT) { e->clipboard=*o; notice(e,L"Object copied"); return; }
    else if(cmd==DUPLICATE) duplicate(e);
    else if(cmd==DELETE_OBJECT) {
        for(unsigned i=0;i<OBJECTS;i++) {
            Object *it=e->doc->items+i;
            if(e->selected[i]) { memset(it,0,sizeof(*it)); *e->doc->items[i].prefab=0; }
            else if(it->mask && it->parent<OBJECTS && e->selected[it->parent]) it->parent=NO_ID;
        }
        select_item(e,NO_ID,false);
    } else if(cmd==UNPARENT) {
        for(unsigned i=0;i<OBJECTS;i++) if(e->selected[i]) e->doc->items[i].parent=(unsigned)arg;
        if(arg<OBJECTS) e->collapsed[arg]=false;
    } else if(cmd==ADD_COMPONENT) {
        o->mask|=arg;
        if(arg==COLLIDER) o->body.half=o->box.size;
    } else if(cmd==REMOVE_COMPONENT) o->mask&=~arg;
    checkpoint(e);
}
