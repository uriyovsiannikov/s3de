#include "legacy.h"
#include <string.h>
#include <wchar.h>

static bool snapshot_read(const wchar_t *file,Document *d,Arena *arena) {
    World *w=world_create(arena);
    if(!w || !scene_load(file,w,&d->camera,NULL)) return false;
    d->sun=(Vec3){.5f,.8f,-.2f};
    unsigned *map=arena_take(arena,w->capacity*sizeof(unsigned),_Alignof(unsigned));
    if(!map) return false;
    bool hall=w->capacity>=24;
    for(unsigned i=0;hall && i<24;i++)
        hall=(w->mask[i]&(LIGHT|BOX))==(LIGHT|BOX) && w->parent[i].id!=UINT32_MAX && w->mesh[i]!=0;
    // Legacy snapshots of the hall used generator ID 3 in the 0.3 scene format.
    d->generator=hall?3:CUSTOM;
    unsigned n=0;
    for(unsigned i=0;i<w->capacity;i++) if(w->mask[i]) map[i]=n++;
    if(n>OBJECTS) return false;
    for(unsigned i=0;i<w->capacity;i++) if(w->mask[i]) {
        Object *o=d->items+map[i];
        *o=object_default(L"Entity",w->local[i].position);
        swprintf(o->name,40,L"Entity %u",i);
        o->mask=w->mask[i];
        o->parent=w->parent[i].id==UINT32_MAX?NO_ID:map[w->parent[i].id];
        o->transform=w->local[i];
        if(o->mask&BOX) {
            o->box=w->box[i]; o->material=w->material[i]; o->surface=w->surface[i];
            // Legacy slots belong to the old renderer. Meridian rebinds them by source entity.
            o->material.texture=0;
            o->surface.normal_map=0;
        }
        if(o->mask&LIGHT) o->light=w->light[i];
        if(o->mask&COLLIDER) o->body=w->body[i];
        o->source=hall?i+1:0;
    }
    return true;
}
bool legacy_read(const wchar_t *file,Document *d) {
    Arena a;
    if(!arena_init(&a,2*1024*1024)) return false;
    Legacy *old=TAKE(&a,Legacy,1);
    bool ok=save_read(file,0x53335003,old,sizeof(*old)) ||
            save_read(file,0x53335002,old,offsetof(Legacy,prefab));
    if(ok) {
        memcpy(d,old,offsetof(Legacy,items));
        for(unsigned i=0;i<OLD_SLOTS;i++) {
            Object *o=d->items+i;
            memcpy(o,old->items[i],OLD_SIZE);
            if(o->parent==OLD_SLOTS) o->parent=NO_ID;
            else if(o->mask && o->parent>=OLD_SLOTS) ok=false;
            memcpy(o->prefab,old->prefab[i],sizeof(o->prefab));
        }
    } else ok=snapshot_read(file,d,&a);
    arena_free(&a);
    return ok;
}
