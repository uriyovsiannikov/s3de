#include "s3de/world.h"

World *world_create(Arena *a) {
    World *w=TAKE(a,World,1);
    if(w) {
        *w=(World){0};
        for(unsigned i=0;i<CAPACITY;i++) w->next[i]=i+1;
    }
    return w;
}
Entity spawn(World *w,Vec3 p) {
    unsigned i=w->head;
    if(i==CAPACITY) return (Entity){CAPACITY,0};
    w->head=w->next[i];
    w->position[i]=p;
    w->mesh[i]=0;
    w->material[i]=(Material){0,1,0};
    w->mask[i]=POSITION;
    return (Entity){i,++w->generation[i]};
}
bool alive(const World *w,Entity e) {
    return e.id<CAPACITY && w->mask[e.id] && w->generation[e.id]==e.generation;
}
void despawn(World *w,Entity e) {
    if(!alive(w,e)) return;
    w->mask[e.id]=0;
    w->next[e.id]=w->head;
    w->head=e.id;
}
