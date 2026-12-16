#include <string.h>
#include "s3de/world.h"

void world_reset(World *w) {
    w->head=0;
    for(unsigned i=0;i<CAPACITY;i++) {
        w->mask[i]=0;
        w->next[i]=i+1;
    }
}
World *world_create(Arena *a) {
    World *w=TAKE(a,World,1);
    if(w) {
        memset(w,0,sizeof(*w));
        world_reset(w);
    }
    return w;
}
Entity spawn(World *w,Vec3 p) {
    unsigned i=w->head;
    if(i==CAPACITY) return (Entity){CAPACITY,0};
    w->head=w->next[i];
    w->cached[i]=0;
    w->local[i]=transform_at(p);
    w->parent[i]=(Entity){CAPACITY,0};
    w->box[i]=(Box){{1,1,1},0,{1,1,1}};
    w->body[i]=(Body){.half={1,1,1}};
    w->light[i]=(Light){0};
    w->mesh[i]=0;
    w->surface[i]=default_surface();
    w->material[i]=(Material){0,1,0};
    w->mask[i]=POSITION;
    return (Entity){i,++w->generation[i]};
}
bool alive(const World *w,Entity e) {
    return e.id<CAPACITY && w->mask[e.id] && w->generation[e.id]==e.generation;
}
void despawn(World *w,Entity e) {
    if(!alive(w,e)) return;
    for(unsigned i=0;i<CAPACITY;i++)
        if(w->mask[i] && w->parent[i].id==e.id) w->parent[i]=ENTITY_NONE;
    w->mask[e.id]=0;
    w->next[e.id]=w->head;
    w->head=e.id;
}
