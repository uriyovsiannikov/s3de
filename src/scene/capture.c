#include "s3de/document.h"
#include <wchar.h>
#include <string.h>

bool document_capture(Document *d,const World *w,Camera camera,unsigned kind,unsigned first,unsigned end) {
    memset(d,0,sizeof(*d));
    d->generator=kind;
    d->camera=camera;
    d->sun=(Vec3){.5f,.8f,-.2f};
    unsigned n=0;
    for(unsigned i=first;i<end && i<w->capacity;i++) if(w->mask[i]) {
        if(i>=OBJECTS) return false;
        Object *o=d->items+i;
        *o=object_default(L"Object",w->local[i].position);
        const wchar_t *label=w->mask[i]&LIGHT?L"Light":w->mask[i]&COLLIDER?L"Body":
            w->mesh[i]?L"Mesh":w->mask[i]&BOX?L"Block":L"Group";
        swprintf(o->name,40,L"%ls %u",label,i);
        o->mask=w->mask[i];
        o->source=kind?i+1:0;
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
    return n && document_valid(d);
}
