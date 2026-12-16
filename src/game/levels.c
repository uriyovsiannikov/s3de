#include "s3de/levels.h"
#include <string.h>

bool scene_switch(Scenes *s,unsigned slot,World *w,Camera *camera) {
    Arena temp;
    if(!s || !w || !camera || slot>=16 || !s->slots[slot].build ||
       !arena_init(&temp,sizeof(World))) return false;
    SceneSlot level=s->slots[slot];
    World *next=world_create(&temp);
    for(unsigned i=0;i<CAPACITY;i++) next->generation[i]=w->generation[i];
    Camera view=*camera;
    bool ok=level.build(next,&view,level.context) && update_transforms(next);
    if(ok) {
        memcpy(w,next,sizeof(*w));
        *camera=view;
        s->active=slot;
    }
    arena_free(&temp);
    return ok;
}
