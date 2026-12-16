#include "s3de/world.h"
#include "s3de/simd.h"
#include <string.h>

EntityRange archetype(const World *w,unsigned mask) {
    if(!mask || mask>=ARCHETYPES) return (EntityRange){0};
    const Archetypes *a=&w->groups;
    return (EntityRange){a->entities+a->begin[mask],a->begin[mask+1]-a->begin[mask]};
}
bool world_sync(World *w) {
    Archetypes *a=&w->groups;
    if(signatures_equal(w->mask,a->signatures,w->capacity,simd_path())) return true;
    unsigned counts[ARCHETYPES]={0},cursor[ARCHETYPES];
    for(unsigned i=0;i<w->capacity;i++) {
        unsigned key=w->mask[i];
        if(key>=ARCHETYPES) return false;
        if(key) counts[key]++;
    }
    for(unsigned k=0;k<ARCHETYPES;k++) {
        cursor[k]=a->begin[k];
        a->begin[k+1]=cursor[k]+counts[k];
    }
    a->light_count=a->render_count=0;
    for(unsigned i=0;i<w->capacity;i++) {
        unsigned k=w->mask[i];
        if(k) a->entities[cursor[k]++]=i;
        // The public light budget keeps stable entity order.
        if(k&LIGHT) a->light_ids[a->light_count++]=i;
    }
    for(unsigned k=0;k<ARCHETYPES;k++) {
        if(!(k&BOX)) continue;
        EntityRange group=archetype(w,k);
        memcpy(a->render_ids+a->render_count,group.ids,group.count*sizeof(unsigned));
        a->render_count+=group.count;
    }
    memcpy(a->signatures,w->mask,w->capacity*sizeof(*w->mask));
    return true;
}
