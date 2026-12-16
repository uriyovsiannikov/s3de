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

enum { UNSEEN, VISITING, DONE, CHANGED };
typedef struct {
    World *world;
    unsigned changed[32],children[32];
    bool invalid[32];
} RootBatch;
static void roots(void *context,unsigned lane) {
    RootBatch *batch=context;
    World *w=batch->world;
    unsigned n=w->groups.begin[ARCHETYPES];
    unsigned begin=lane*n/32,end=(lane+1)*n/32;
    unsigned changed=0,children=0;
    for(unsigned row=begin;row<end;row++) {
        unsigned i=w->groups.entities[row];
        if(w->parent[i].id!=UINT32_MAX) { children++; continue; }
        if(w->cached[i] && w->cached_parent[i].id==UINT32_MAX &&
           !memcmp(w->cached_local+i,w->local+i,sizeof(Transform))) {
            w->state[i]=DONE;
            continue;
        }
        if(!affine_local(w->local[i],w->global+i) || !finite3(w->global[i].x) ||
           !finite3(w->global[i].y) || !finite3(w->global[i].z)) {
            batch->invalid[lane]=true;
            return;
        }
        w->cached_local[i]=w->local[i];
        w->cached_parent[i]=w->parent[i];
        w->cached[i]=1;
        w->state[i]=CHANGED;
        changed++;
    }
    batch->changed[lane]=changed;
    batch->children[lane]=children;
}
bool update_transforms(World *w) { return update_transforms_parallel(w,NULL); }
bool update_transforms_parallel(World *w,Jobs *jobs) {
    if(!world_sync(w)) goto invalid;
    unsigned char *state=w->state;
    memset(state,0,w->capacity);
    w->recomputed=0;
    if(w->groups.begin[ARCHETYPES]>=8192) {
        RootBatch batch={.world=w};
        jobs_run(jobs,roots,&batch,32);
        unsigned children=0;
        for(unsigned i=0;i<32;i++) {
            if(batch.invalid[i]) goto invalid;
            children+=batch.children[i];
            w->recomputed+=batch.changed[i];
        }
        if(!children) return true;
    }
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
