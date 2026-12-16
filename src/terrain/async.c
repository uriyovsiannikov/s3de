#include "grid.h"

static void generate(void *context,unsigned index) {
    (void)index;
    Terrain *t=context;
    for(unsigned i=0;i<t->generated;i++) terrain_build(t,i);
}
bool terrain_busy(const Terrain *t) { return t && t->active; }

bool terrain_tick(Terrain *t,Renderer *r,World *w,Vec3 eye,unsigned uploads) {
    if(!t || !w || !r || !uploads) return false;
    if(t->active) {
        if(!background_poll(&t->worker)) return true;
        return terrain_publish(t,r,w,uploads);
    }
    if(!terrain_plan(t,eye)) return false;
    if(!t->generated) return terrain_publish(t,r,w,uploads);
    t->active=background_start(&t->worker,generate,t);
    return t->active;
}
