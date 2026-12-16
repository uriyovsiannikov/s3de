#include "s3de/runtime.h"
#include "s3de/project.h"
#include <string.h>

bool game_sound(void *,const wchar_t *);
void game_audio_tick(Simulation *);
void game_audio_close(Simulation *);
Environment environment(const Document *d,float time) {
    return (Environment){.sun=d->sun,.water=true,.water_level=-.35f,.fog=.006f,
        .wave_height=.045f,.wind=.23f,.scattering=.54f,.clouds=.28f,.time=time,
        .reflections=true,.contact_distance=.5f};
}
void sim_end(Simulation *s) {
    game_audio_close(s);
    if(s->level.data) arena_free(&s->level);
    if(s->memory.data) arena_free(&s->memory);
    memset(s,0,sizeof(*s));
}
static bool reload(Simulation *s,unsigned i) {
    wchar_t file[260];
    const wchar_t *name=s->document->items[i].script;
    if(!resource_path(file,s->stage->root,name)) return false;
    const wchar_t *ext=wcsrchr(name,L'.');
    if(ext && !_wcsicmp(ext,L".s3bc")) return s->fibers[i] || script_load(s->programs[i],file);
    return script_refresh(s->programs[i],file,NULL);
}
bool sim_start(Simulation *s,Stage *stage,const Document *d) {
    sim_end(s);
    s->stage=stage;
    s->document=d;
    s->host.camera=d->camera;
    s->host.context=s;
    s->host.sound=game_sound;
    s->gravity=(Vec3){0,-9.81f,0};
    if(stage->generated && stage->driver->start) stage->driver->start(s);
    if(!arena_init(&s->memory,6*1024*1024)) return false;
    s->physics=physics_create(&s->memory,stage->world);
    if(!s->physics) goto fail;
    for(unsigned i=0;i<OBJECTS;i++) if(d->items[i].mask && *d->items[i].script) {
        for(unsigned j=0;j<s->unique;j++) {
            unsigned k=s->sources[j];
            if(!_wcsicmp(d->items[k].script,d->items[i].script)) {
                s->programs[i]=s->programs[k];
                break;
            }
        }
        if(!s->programs[i]) {
            s->programs[i]=script_create(&s->memory);
            if(!s->programs[i] || !reload(s,i)) goto fail;
            s->sources[s->unique++]=i;
        }
        s->scripted[s->instances++]=i;
        s->fibers[i]=script_start(&s->memory,s->programs[i],stage->world,stage->ids[i],&s->events);
        if(!s->fibers[i]) goto fail;
        script_host(s->fibers[i],&s->host);
    }
    return true;
fail:
    sim_end(s);
    return false;
}
bool sim_step(Simulation *s,float dt) {
    s->accumulator+=fminf(.1f,dt);
    while(s->accumulator>=PHYSICS_DT) {
        if(s->unique && !s->stage->disable_reload && !project_mounted() && s->tick && s->tick%120==0)
            for(unsigned j=0;j<s->unique;j++) reload(s,s->sources[j]);
        for(unsigned j=0;j<s->instances;j++) {
            unsigned i=s->scripted[j];
            if(script_tick(s->fibers[i],PHYSICS_DT,256)==VM_ERROR) return false;
        }
        GameEvent ev;
        while(event_receive(&s->events,&ev))
            for(unsigned j=0;j<s->instances;j++) script_event(s->fibers[s->scripted[j]],ev);
        if(!physics_sync(s->physics) || !camera_step(s)) return false;
        physics_step(s->physics,s->gravity);
        s->tick++;
        if(s->host.next_scene) break;
        s->accumulator-=PHYSICS_DT;
    }
    game_audio_tick(s);
    return true;
}
