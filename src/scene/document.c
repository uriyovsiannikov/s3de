#include "s3de/document.h"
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
    if(!d || !finite3(d->camera.position) || !isfinite(d->camera.pitch+d->camera.yaw) ||
       !finite3(d->sun) || dot3(d->sun,d->sun)<.001f) return false;
    for(unsigned i=0;i<TILE_SIDE*TILE_SIDE;i++) if(!isfinite(d->heights[i])) return false;
    for(unsigned i=0;i<OBJECTS;i++) {
        const Object *o=d->items+i;
        if(!leaf(d->items[i].prefab)) return false;
        if(!o->mask) continue;
        Affine a;
        Vec3 b=o->box.size;
        if((o->source && !d->generator) || o->mask>15 || !(o->mask&POSITION) || o->name[39] || !leaf(o->model) ||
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
