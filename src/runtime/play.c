#include "s3de/runtime.h"
#include "../../demo/runtime/generated.h"
#include "s3de/project.h"
#include <string.h>

Environment environment(const Document *d,float time) {
    return (Environment){.sun=d->sun,.water=true,.water_level=-.35f,.fog=.006f,
        .wave_height=.045f,.wind=.23f,.scattering=.54f,.clouds=.28f,.time=time,
        .reflections=true,.contact_distance=.5f};
}
void sim_end(Simulation *s) {
    if(s->memory.data) arena_free(&s->memory);
    memset(s,0,sizeof(*s));
}
static bool reload(Simulation *s,unsigned i) {
    wchar_t file[260];
    return resource_path(file,s->stage->root,s->document->items[i].script) &&
        script_refresh(s->programs[i],file,NULL);
}
bool sim_start(Simulation *s,Stage *stage,const Document *d) {
    sim_end(s);
    s->stage=stage;
    s->document=d;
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
    if(!arena_init(&s->memory,6*1024*1024)) return false;
    s->physics=physics_create(&s->memory,stage->world);
    if(!s->physics) goto fail;
    for(unsigned i=0;i<OBJECTS;i++) if(d->items[i].mask && *d->items[i].script) {
        s->programs[i]=script_create(&s->memory);
        if(!s->programs[i] || !reload(s,i)) goto fail;
        s->fibers[i]=script_start(&s->memory,s->programs[i],stage->world,stage->ids[i],&s->events);
        if(!s->fibers[i]) goto fail;
    }
    return true;
fail:
    sim_end(s);
    return false;
}
bool sim_step(Simulation *s,float dt) {
    s->accumulator+=fminf(.1f,dt);
    while(s->accumulator>=PHYSICS_DT) {
        for(unsigned i=0;i<OBJECTS;i++) if(s->fibers[i]) {
            if(s->tick && s->tick%120==0) reload(s,i);
            if(script_tick(s->fibers[i],PHYSICS_DT,256)==VM_ERROR) return false;
        }
        GameEvent ev;
        while(event_receive(&s->events,&ev))
            for(unsigned i=0;i<OBJECTS;i++) if(s->fibers[i]) script_event(s->fibers[i],ev);
        if(!physics_sync(s->physics)) return false;
        physics_step(s->physics,(Vec3){0,s->document->generator==MERIDIAN?-12.f:-9.81f,0});
        s->tick++;
        s->accumulator-=PHYSICS_DT;
    }
    return true;
}
