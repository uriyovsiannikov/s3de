#include "generated.h"
#include <wchar.h>

bool generated_capture(Stage *s,unsigned kind,Document *d) {
    if(!kind || !generate(s,kind)) return false;
    Generated *g=s->generated;
    if(!document_capture(d,s->world,g->camera,kind,g->first,g->end)) return false;
    if(kind==HARBOR) {
        wcscpy(d->items[g->harbor.beacon].name,L"Beacon");
        for(unsigned j=0;j<FLOATS;j++) swprintf(d->items[g->harbor.boats[j].id].name,40,L"Boat %u",j+1);
    }
    if(kind==ALPINE) {
        wcscpy(d->items[g->life.player.root.id].name,L"Player");
        for(unsigned j=0;j<DEER;j++) swprintf(d->items[g->life.herd[j].figure.root.id].name,40,L"Deer %u",j+1);
    }
    return true;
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
