#include "generated.h"

static bool reset(Stage *stage,const Document *d) {
    if(!generated_reset(stage,d)) return false;
    Generated *g=stage->generated;
    stage->base=g->base;
    stage->first=g->first;
    stage->end=g->end;
    return true;
}
static void start(Simulation *s) {
    Stage *stage=s->stage;
    const Document *d=s->document;
    Generated *g=stage->generated;
    if(g) {
        g->camera=d->camera;
        if(g->kind==ALPINE) {
            Life *l=&g->life;
            World *w=stage->world;
            l->feet=w->local[l->player.root.id].position;
            for(int i=0;i<DEER;i++) l->agents[i].position=w->local[l->herd[i].figure.root.id].position;
            for(int i=0;i<CRATES;i++) {
                Transform t=w->local[l->crates[i].id];
                l->bodies[i].shape.center=t.position;
                l->bodies[i].shape.rotation=t.rotation;
            }
        }
        if(g->kind==HARBOR) for(int i=0;i<FLOATS;i++) {
            Transform t=stage->world->local[g->harbor.boats[i].id];
            g->harbor.hulls[i].shape.center=t.position;
            g->harbor.hulls[i].shape.rotation=t.rotation;
        }
    }
    if(g->kind==MERIDIAN) s->gravity.y=-12;
}
const StageDriver sample_driver={reset,sample_close,start,sample_frame,sample_key,sample_camera};
