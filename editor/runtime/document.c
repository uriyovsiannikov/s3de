#include "generated.h"
#include <wchar.h>
#include <string.h>
Object object_default(const wchar_t *name,Vec3 p) {
    Object o={.mask=POSITION|BOX,.parent=NO_ID,.transform=transform_at(p),
        .box={{1,1,1},0,{.8f,.8f,.8f}},.material={0,1,0},.surface=default_surface(),
        .body={.half={1,1,1}},.light={{1,.74f,.38f},8}};
    wcsncpy(o.name,name,39);
    return o;
}
static bool leaf(const wchar_t *s) {
    return !s[79] && !wcspbrk(s,L"/\\:") && wcscmp(s,L"..") && wcscmp(s,L".");
}
bool document_valid(const Document *d) {
    if(!d || d->generator>MERIDIAN || !finite3(d->camera.position) || !isfinite(d->camera.pitch+d->camera.yaw) ||
       !finite3(d->sun) || dot3(d->sun,d->sun)<.001f) return false;
    for(unsigned i=0;i<TILE_SIDE*TILE_SIDE;i++) if(!isfinite(d->heights[i])) return false;
    for(unsigned i=0;i<OBJECTS;i++) {
        const Object *o=d->items+i;
        if(!leaf(d->items[i].prefab)) return false;
        if(!o->mask) continue;
        Affine a;
        Vec3 b=o->box.size;
        if(o->mask>15 || !(o->mask&POSITION) || o->name[39] || !leaf(o->model) ||
           !leaf(o->texture) || !leaf(o->script) || !affine_local(o->transform,&a) ||
           !valid_body(o->body) || !valid_surface(o->surface) || !finite3(o->box.color) ||
           !finite3(b) || b.x<=0 || b.y<=0 || b.z<=0 || !finite3(o->light.color) ||
           !isfinite(o->light.radius+o->material.emission+o->material.repeat+o->box.yaw) ||
           (o->parent!=NO_ID && (o->mask&COLLIDER) && o->body.inverse_mass>0)) return false;
        unsigned p=o->parent;
        for(unsigned j=0;p!=NO_ID;j++) {
            if(p>=OBJECTS || !d->items[p].mask || j>=OBJECTS) return false;
            p=d->items[p].parent;
        }
    }
    return true;
}
bool stage_apply(Stage *s,const Document *d) {
    if(!s || !document_valid(d)) return false;
    World *w=s->world;
    for(unsigned i=0;i<OBJECTS;i++) if(d->items[i].mask && d->items[i].terrain) {
        if(!stage_terrain(s,d->heights)) return false;
        break;
    }
    if(!generated_reset(s,d)) return false;
    bool used[OBJECTS]={0};
    for(unsigned i=0;i<OBJECTS;i++) {
        const Object *o=d->items+i;
        s->ids[i]=ENTITY_NONE;
        if(!o->mask) continue;
        Entity e;
        if(o->source && s->generated) {
            unsigned k=o->source-1;
            if(k>=OBJECTS || k<s->generated->first || k>=s->generated->end || k>=w->capacity || !w->mask[k] || used[k]) return false;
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
        if(o->source && s->generated) {
            World *base=s->generated->base;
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
