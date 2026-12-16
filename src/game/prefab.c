#include "s3de/levels.h"

bool instantiate(World *w,const PrefabNode *nodes,unsigned count,Vec3 origin,Entity *out) {
    if(!w || !nodes || !out || !count || count>w->limit) return false;
    unsigned n=0;
    while(n<count) {
        const PrefabNode *v=nodes+n;
        bool root=v->parent==UINT32_MAX || (count<=CAPACITY && v->parent==CAPACITY);
        if(v->mask>=ARCHETYPES || (!root && v->parent>=n)) break;
        Entity e=spawn(w,v->local.position);
        if(e.id==UINT32_MAX) break;
        unsigned i=e.id;
        out[n++]=e;
        w->local[i]=v->local;
        if(root) w->local[i].position=vadd(origin,v->local.position);
        else if(!set_parent(w,e,out[v->parent])) break;
        w->mask[i]|=v->mask;
        if(v->mask&BOX) {
            w->box[i]=v->box;
            w->material[i]=v->material;
            w->surface[i]=v->surface;
            w->mesh[i]=v->mesh;
        }
        if(v->mask&LIGHT) w->light[i]=v->light;
        if(v->mask&COLLIDER) w->body[i]=v->body;
        if(n==count) return true;
    }
    while(n) despawn(w,out[--n]);
    return false;
}
