#include "generated.h"
#include <wchar.h>
#include <string.h>

bool generated_capture(Stage *s,unsigned kind,Document *d) {
    if(!kind || !generate(s,kind)) return false;
    Generated *g=s->generated;
    World *w=s->world;
    memset(d,0,sizeof(*d));
    d->generator=kind;
    d->camera=g->camera;
    d->sun=(Vec3){.5f,.8f,-.2f};
    unsigned n=0;
    for(unsigned i=g->first;i<g->end && i<w->capacity;i++) if(w->mask[i]) {
        if(i>=OBJECTS) return false;
        Object *o=d->items+i;
        *o=object_default(L"Object",w->local[i].position);
        const wchar_t *label=w->mask[i]&LIGHT?L"Light":w->mask[i]&COLLIDER?L"Body":
            w->mesh[i]?L"Mesh":w->mask[i]&BOX?L"Block":L"Group";
        swprintf(o->name,40,L"%ls %u",label,i);
        o->mask=w->mask[i];
        o->source=i+1;
        o->transform=w->local[i];
        o->parent=w->parent[i].id==UINT32_MAX?NO_ID:w->parent[i].id;
        o->body=w->body[i];
        o->box=w->box[i];
        o->light=w->light[i];
        o->surface=w->surface[i];
        o->material=w->material[i];
        o->material.texture=o->surface.normal_map=0;
        n++;
    }
    if(kind==HARBOR) {
        wcscpy(d->items[g->harbor.beacon].name,L"Beacon");
        for(unsigned j=0;j<FLOATS;j++) swprintf(d->items[g->harbor.boats[j].id].name,40,L"Boat %u",j+1);
    }
    if(kind==ALPINE) {
        wcscpy(d->items[g->life.player.root.id].name,L"Player");
        for(unsigned j=0;j<DEER;j++) swprintf(d->items[g->life.herd[j].figure.root.id].name,40,L"Deer %u",j+1);
    }
    return n && document_valid(d);
}
bool generated_reset(Stage *s,const Document *d) {
    if(!s->generated || s->generated->kind!=d->generator) {
        if(!generate(s,d->generator)) return false;
    }
    Generated *g=s->generated;
    if(!g) return true;
    World *w=s->world;
    if(g->valley.terrain) terrain_clear(g->valley.terrain,s->gpu,w);
    if(!world_copy(w,g->base)) return false;
    for(unsigned i=g->first;i<g->end && i<w->capacity;i++) if(w->mask[i]) {
        w->mask[i]=POSITION;
        w->parent[i]=ENTITY_NONE;
    }
    return true;
}
