#include "s3de/world.h"
#include <string.h>

#define COLUMNS(X) \
    X(next) X(generation) X(mask) X(local) X(parent) X(global) X(box) X(mesh) \
    X(surface) X(material) X(body) X(light) X(cached_local) X(cached_parent) X(cached) \
    X(state) X(path) X(groups.signatures) X(groups.entities) X(groups.render_ids) X(groups.light_ids)

World *world_create_limit(Arena *arena,unsigned limit) {
    if(!limit || limit>ECS_LIMIT) return NULL;
    World *w=TAKE(arena,World,1);
    if(!w) return NULL;
    *w=(World){.limit=limit,.head=UINT32_MAX};
#define RESERVE(k) if(!(w->k=arena_column(arena,limit*sizeof(*w->k)))) return NULL;
    COLUMNS(RESERVE)
#undef RESERVE
    return world_reserve(w,limit<CAPACITY?limit:CAPACITY)?w:NULL;
}
World *world_create(Arena *arena) { return world_create_limit(arena,ECS_LIMIT); }
bool world_reserve(World *w,unsigned count) {
    if(!w || count>w->limit) return false;
    if(count<=w->capacity) return true;
    unsigned n=(count+ECS_CHUNK-1)/ECS_CHUNK*ECS_CHUNK;
    if(n>w->limit) n=w->limit;
#define GROW(k) if(!column_commit(w->k,n*sizeof(*w->k))) return false;
    COLUMNS(GROW)
#undef GROW
    unsigned *end=&w->head;
    while(*end!=UINT32_MAX) end=w->next+*end;
    *end=w->capacity;
    for(unsigned i=w->capacity;i<n;i++) w->next[i]=i+1;
    w->next[n-1]=UINT32_MAX;
    w->capacity=n;
    return true;
}
bool world_copy(World *dest,const World *src) {
    if(dest==src) return true;
    if(!world_reserve(dest,src->capacity)) return false;
    world_reset(dest);
#define COPY(k) memcpy(dest->k,src->k,src->capacity*sizeof(*src->k));
    COLUMNS(COPY)
#undef COPY
    dest->head=src->head;
    if(dest->capacity>src->capacity) {
        unsigned *tail=&dest->head;
        while(*tail!=UINT32_MAX) tail=dest->next+*tail;
        *tail=src->capacity;
    }
    memcpy(dest->groups.begin,src->groups.begin,sizeof(src->groups.begin));
    dest->groups.light_count=src->groups.light_count;
    dest->groups.render_count=src->groups.render_count;
    return true;
}
