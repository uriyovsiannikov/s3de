#include "editor.h"
extern const StageDriver sample_driver;
#include <string.h>
void notice(Editor *e,const wchar_t *text) {
    swprintf(e->status,160,L"%.155ls",text);
    wcscpy(e->log[e->logged++%LOGS],e->status);
}
void select_item(Editor *e,unsigned id,bool multi) {
    if(!multi) memset(e->selected,0,sizeof(e->selected));
    if(id<OBJECTS && e->doc->items[id].mask) {
        e->selected[id]=!e->selected[id];
        if(e->selected[id]) { e->primary=id; return; }
    }
    e->primary=NO_ID;
    for(unsigned i=0;i<OBJECTS;i++) if(e->selected[i] && e->doc->items[i].mask) e->primary=i;
}
bool sync_scene(Editor *e) {
    return stage_apply(&e->scene,e->doc) && physics_sync(e->physics);
}
bool editor_init(Editor *e,Renderer *gpu) {
    Arena *a=&e->memory;
    e->scene=(Stage){.driver=&sample_driver,.gpu=gpu,.world=world_create_limit(a,OBJECTS),.arena=a};
    e->play.world=world_create_limit(a,OBJECTS);
    e->scene.jobs=e->jobs=jobs_create(a,4);
    e->doc=TAKE(a,Document,1);
    if(!e->scene.world || !e->play.world || !e->jobs || !e->doc || !debug_reserve(gpu,16384)) return false;
    e->physics=physics_create(a,e->scene.world);
    for(int i=0;i<HISTORY;i++) if(!(e->history.states[i]=arena_column(a,sizeof(Document)))) return false;
    e->asset=-1;
    e->axis=-1;
    e->tool=MOVE_TOOL;
    e->brush=1;
    starter(e->doc);
    e->camera=e->doc->camera;
    for(unsigned i=0;i<OBJECTS;i++) e->collapsed[i]=e->doc->items[i].mask==POSITION;
    select_item(e,6,false);
    history_reset(e);
    notice(e,L"Scene ready");
    return e->physics && sync_scene(e);
}
bool play_begin(Editor *e) {
    if(e->running) return true;
    World *copy=e->play.world;
    generated_close(&e->scene);
    e->play=e->scene;
    e->play.world=copy;
    if(!game_begin(&e->sim,&e->play,e->doc,&e->project,e->active_map)) {
        generated_close(&e->play);
        sync_scene(e);
        notice(e,L"Play failed. Check scripts and colliders.");
        return false;
    }
    e->running=e->game=true;
    e->paused=false;
    notice(e,L"Playing a copy of the scene");
    return true;
}
void play_end(Editor *e) {
    if(!e->running) return;
    sim_end(&e->sim);
    generated_close(&e->play);
    e->scene.library=e->play.library;
    e->scene.terrain_mesh=e->play.terrain_mesh;
    memcpy(e->scene.baked,e->play.baked,sizeof(e->scene.baked));
    if(!sync_scene(e)) { e->quit=true; return; }
    e->pending_step=0;
    e->running=e->paused=e->game=false;
    notice(e,L"Stopped");
}
