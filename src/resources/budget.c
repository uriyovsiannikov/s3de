#include "internal.h"

void evict(Resources *r,Asset *a) {
    if(!a || a->refs || !a->slot) return;
    release_slot(r->renderer,a->type==ASSET_MESH,a->slot);
    r->resident-=a->bytes;
    a->slot=0;
    a->bytes=0;
}
bool make_room(Resources *r,size_t extra) {
    if(!r->budget && !r->ceiling) return true;
    if(extra>r->budget) return false;
    while(r->resident>r->budget-extra) {
        Asset *old=NULL;
        for(unsigned i=0;i<r->capacity;i++) {
            Asset *a=r->entries+i;
            if(!a->refs && a->slot && (!old || a->age<old->age)) old=a;
        }
        if(!old) return false;
        evict(r,old);
    }
    return true;
}
bool resources_budget(Resources *r,size_t bytes) {
    if(!r) return false;
    size_t old=r->budget,ceiling=r->ceiling;
    r->ceiling=0;
    r->budget=bytes;
    if(!bytes) for(unsigned i=0;i<r->capacity;i++) evict(r,r->entries+i);
    if(make_room(r,0)) return true;
    r->budget=old;
    r->ceiling=ceiling;
    return false;
}
size_t resources_resident(const Resources *r) { return r?r->resident:0; }
