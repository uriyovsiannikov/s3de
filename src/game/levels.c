#include "s3de/levels.h"

bool scene_switch(Scenes *s,unsigned slot,World *w,Camera *camera) {
    Arena temp;
    if(!s || !w || !camera || slot>=16 || !s->slots[slot].build ||
       !arena_init(&temp,sizeof(World))) return false;
    SceneSlot level=s->slots[slot];
    World *next=world_create_limit(&temp,w->limit);
    if(!next || !world_reserve(next,w->capacity)) {
        arena_free(&temp);
        return false;
    }
    for(unsigned i=0;i<w->capacity;i++) next->generation[i]=w->generation[i];
    Camera view=*camera;
    bool ok=level.build(next,&view,level.context) && update_transforms(next) && world_copy(w,next);
    if(ok) {
        *camera=view;
        s->active=slot;
    }
    arena_free(&temp);
    return ok;
}
