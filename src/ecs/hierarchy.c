#include "s3de/world.h"

bool set_parent(World *w,Entity child,Entity parent) {
    if(!alive(w,child)) return false;
    Entity ancestor=parent;
    for(unsigned n=0;ancestor.id!=CAPACITY;n++) {
        if(n==CAPACITY || !alive(w,ancestor) || ancestor.id==child.id) return false;
        ancestor=w->parent[ancestor.id];
    }
    w->parent[child.id]=parent;
    return true;
}

bool update_transforms(World *w) {
    if(!world_sync(w)) return false;
    enum { UNSEEN, VISITING, DONE };
    unsigned char state[CAPACITY]={0};
    unsigned path[CAPACITY];
    for(unsigned row=0;row<w->groups.begin[ARCHETYPES];row++) {
        unsigned i=w->groups.entities[row];
        if(state[i]==DONE) continue;
        unsigned node=i,depth=0;
        while(state[node]!=DONE) {
            if(state[node]==VISITING) return false;
            state[node]=VISITING;
            path[depth++]=node;
            Entity parent=w->parent[node];
            if(parent.id==CAPACITY) break;
            if(!alive(w,parent)) return false;
            node=parent.id;
        }
        while(depth) {
            node=path[--depth];
            unsigned parent=w->parent[node].id;
            Affine a;
            if(!affine_local(w->local[node],&a)) return false;
            if(parent!=CAPACITY) a=affine_join(w->global[parent],a);
            if(!finite3(a.position) || !finite3(a.x) || !finite3(a.y) || !finite3(a.z)) return false;
            w->global[node]=a;
            state[node]=DONE;
        }
    }
    return true;
}
