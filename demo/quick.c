#include "s3de/document.h"
#include "runtime/ids.h"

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
    bool ok=save?(document_capture(d,w,*camera,MERIDIAN,0,w->capacity) && stage_write(path,d)):
        (stage_read(path,d) && apply(w,camera,d,&a));
    arena_free(&a);
    return ok;
}
