#include "s3de/world.h"
#include <string.h>

bool set_parent(World *w,Entity child,Entity parent) {
    if(!alive(w,child)) return false;
    Entity ancestor=parent;
    for(unsigned n=0;ancestor.id!=UINT32_MAX;n++) {
        if(n==w->capacity || !alive(w,ancestor) || ancestor.id==child.id) return false;
        ancestor=w->parent[ancestor.id];
    }
    w->parent[child.id]=parent;
    return true;
}

bool update_transforms(World *w) {
    if(!world_sync(w)) goto invalid;
    enum { UNSEEN, VISITING, DONE, CHANGED };
    unsigned char *state=w->state;
    memset(state,0,w->capacity);
    w->recomputed=0;
    unsigned *path=w->path;
    for(unsigned row=0;row<w->groups.begin[ARCHETYPES];row++) {
        unsigned i=w->groups.entities[row];
        if(state[i]>=DONE) continue;
        unsigned node=i,depth=0;
        while(state[node]<DONE) {
            if(state[node]==VISITING) goto invalid;
            state[node]=VISITING;
            path[depth++]=node;
            Entity parent=w->parent[node];
            if(parent.id==UINT32_MAX) break;
            if(!alive(w,parent)) goto invalid;
            node=parent.id;
        }
        while(depth) {
            node=path[--depth];
            unsigned parent=w->parent[node].id;
            if(w->cached[node] && (parent==UINT32_MAX || state[parent]!=CHANGED) &&
               !memcmp(w->cached_parent+node,w->parent+node,sizeof(Entity)) &&
               !memcmp(w->cached_local+node,w->local+node,sizeof(Transform))) {
                state[node]=DONE;
                continue;
            }
            Affine a;
            if(!affine_local(w->local[node],&a)) goto invalid;
            if(parent!=UINT32_MAX) a=affine_join(w->global[parent],a);
            if(!finite3(a.position) || !finite3(a.x) || !finite3(a.y) || !finite3(a.z)) goto invalid;
            w->global[node]=a;
            w->cached_local[node]=w->local[node];
            w->cached_parent[node]=w->parent[node];
            w->cached[node]=1;
            w->recomputed++;
            state[node]=CHANGED;
        }
    }
    return true;
invalid:
    memset(w->cached,0,w->capacity);
    return false;
}
