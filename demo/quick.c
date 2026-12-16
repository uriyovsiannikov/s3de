#include "s3de/document.h"
#include <wchar.h>

// Runtime IDs are stable for the authored Meridian controller and animation tracks.
static bool capture(World *w,Camera camera,Document *d) {
    d->camera=camera;
    d->sun=(Vec3){.5f,.8f,-.2f};
    d->generator=MERIDIAN;
    for(unsigned i=0;i<w->capacity;i++) if(w->mask[i]) {
        if(i>=OBJECTS) return false;
        Object *o=d->items+i;
        *o=object_default(L"Entity",w->local[i].position);
        swprintf(o->name,40,L"Entity %u",i);
        o->mask=w->mask[i];
        o->parent=w->parent[i].id==UINT32_MAX?NO_ID:w->parent[i].id;
        o->source=i+1;
        o->transform=w->local[i];
        o->box=w->box[i];
        o->light=w->light[i];
        o->material=w->material[i];
        o->surface=w->surface[i];
        o->material.texture=o->surface.normal_map=0;
        o->body=w->body[i];
    }
    return document_valid(d);
}
static bool apply(World *w,Camera *camera,const Document *d,Arena *a) {
    if(d->generator!=MERIDIAN) return false;
    World *next=world_create_limit(a,w->limit);
    if(!next || !world_copy(next,w)) return false;
    for(unsigned i=0;i<OBJECTS;i++) {
        const Object *o=d->items+i;
        if(!o->mask) {
            if(i<w->capacity && w->mask[i]) return false;
            continue;
        }
        if(i>=w->capacity || !w->mask[i] || o->source!=i+1 || *o->model || *o->texture) return false;
        next->mask[i]=o->mask;
        next->local[i]=o->transform;
        next->box[i]=o->box;
        next->body[i]=o->body;
        next->light[i]=o->light;
        next->material[i]=o->material;
        next->surface[i]=o->surface;
        next->material[i].texture=w->material[i].texture;
        next->surface[i].normal_map=w->surface[i].normal_map;
        if(o->parent!=NO_ID && o->parent>=w->capacity) return false;
        next->parent[i]=o->parent==NO_ID?ENTITY_NONE:(Entity){o->parent,w->generation[o->parent]};
    }
    if(!update_transforms(next) || !world_copy(w,next)) return false;
    *camera=d->camera;
    return true;
}
bool meridian_snapshot(const wchar_t *path,World *w,Camera *camera,bool save) {
    Arena a;
    if(!arena_init(&a,sizeof(Document)+sizeof(World)+64)) return false;
    Document *d=TAKE(&a,Document,1);
    bool ok=save?(capture(w,*camera,d) && stage_write(path,d)):
        (stage_read(path,d) && apply(w,camera,d,&a));
    arena_free(&a);
    return ok;
}
