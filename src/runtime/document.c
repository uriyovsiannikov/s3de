#include "s3de/runtime.h"

bool stage_apply(Stage *s,const Document *d) {
    if(!s || !document_valid(d)) return false;
    World *w=s->world;
    for(unsigned i=0;i<OBJECTS;i++) if(d->items[i].mask && d->items[i].terrain) {
        if(!stage_terrain(s,d->heights)) return false;
        break;
    }
    if(d->generator) {
        if(!s->driver || !s->driver->reset(s,d)) return false;
    } else {
        generated_close(s);
        world_reset(w);
    }
    bool used[OBJECTS]={0};
    for(unsigned i=0;i<OBJECTS;i++) {
        const Object *o=d->items+i;
        s->ids[i]=ENTITY_NONE;
        if(!o->mask) continue;
        Entity e;
        if(o->source && s->base) {
            unsigned k=o->source-1;
            if(k>=OBJECTS || k<s->first || k>=s->end || k>=w->capacity || !w->mask[k] || used[k]) return false;
            used[k]=true;
            e=(Entity){k,w->generation[k]};
        } else e=spawn(w,o->transform.position);
        if(!alive(w,e)) return false;
        s->ids[i]=e;
        unsigned k=e.id;
        w->mask[k]=o->mask;
        w->local[k]=o->transform;
        w->body[k]=o->body;
        w->box[k]=o->box;
        w->light[k]=o->light;
        w->material[k]=o->material;
        w->surface[k]=o->surface;
        if(!stage_bind(s,o,k)) return false;
        if(o->source && s->base) {
            const World *base=s->base;
            if(!*o->model && !o->terrain) w->mesh[k]=base->mesh[k];
            if(!*o->texture && !w->material[k].texture) w->material[k].texture=base->material[k].texture;
            w->surface[k].normal_map=base->surface[k].normal_map;
        }
    }
    for(unsigned i=0;i<OBJECTS;i++) {
        const Object *o=d->items+i;
        if(o->mask && o->parent!=NO_ID && !set_parent(w,s->ids[i],s->ids[o->parent])) return false;
    }
    return update_transforms(w);
}
