#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/runtime.h"

static Camera *camera(Simulation *sim) {
    Stage *s=sim->stage;
    return s->generated && s->driver->camera?s->driver->camera(s):&sim->host.camera;
}
void game_look(Simulation *sim,int dx,int dy) {
    if(!sim->stage) return;
    Camera *c=camera(sim);
    c->yaw+=dx*.005f;
    c->pitch=fmaxf(-1.55f,fminf(1.55f,c->pitch-dy*.005f));
}
bool game_begin(Simulation *sim,Stage *s,const Document *d,const Project *p,unsigned active) {
    if(!stage_apply(s,d) || !sim_start(sim,s,d)) return false;
    sim->project=p;
    sim->active=active;
    return true;
}
static bool change_scene(Simulation *sim) {
    const Project *p=sim->project;
    Stage *s=sim->stage;
    unsigned index=sim->host.next_scene-1;
    if(index>=MAPS) return false;
    if(s->scene_numbers) index=s->scene_numbers[index]-1;
    wchar_t file[260];
    Arena level;
    if(!p || index>=p->count || !map_path(file,s->root,p->maps[index]) ||
       !arena_init(&level,sizeof(Document))) return false;
    Document *d=TAKE(&level,Document,1);
    if(!d || !stage_read(file,d)) { arena_free(&level); return false; }
    sim_end(sim);
    generated_close(s);
    stage_clear(s);
    if(!game_begin(sim,s,d,p,index)) { arena_free(&level); return false; }
    sim->level=level;
    return true;
}
bool game_frame(Simulation *sim,Camera view,float dt,bool controlled,bool game) {
    if(!sim->stage) return false;
    if(dt>0) {
        BYTE keys[256]={0};
        if(controlled) GetKeyboardState(keys);
        for(unsigned k=0;k<256;k++) sim->host.keys[k]=(keys[k]&0x80)!=0;
        sim->host.camera=*camera(sim);
        if(!sim_step(sim,dt)) return false;
        *camera(sim)=sim->host.camera;
    }
    if(sim->host.next_scene && !change_scene(sim)) return false;
    return scene_render(sim->stage,sim->document,sim,game?*camera(sim):view,dt,controlled,game);
}
