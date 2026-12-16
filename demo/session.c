#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "session.h"
#include <wchar.h>

static void refresh(void *context,GameEvent e) {
    (void)e;
    Session *s=context;
    wchar_t file[MAX_PATH];
    DWORD n=GetModuleFileNameW(NULL,file,MAX_PATH);
    if(!n || n>=MAX_PATH) return;
    wchar_t *leaf=wcsrchr(file,L'\\');
    if(!leaf || leaf-file+10>MAX_PATH) return;
    wcscpy(leaf+1,L"game.dll");
    module_refresh(&s->module,file,sizeof(s->time));
}
static void play(void *context,float dt) {
    Session *s=context;
    if(s->module.step) s->module.step(&s->time,dt);
    else s->time+=dt;
}
void session_start(Session *s) {
    event_listen(&s->events,(Listener){1,refresh,s});
    timer_start(&s->timers,0,.75,(GameEvent){.type=1});
    state_push(&s->states,(GameState){.context=s,.tick=play});
}
void session_pause(Session *s,bool paused) {
    if(paused && s->states.depth==1) state_push(&s->states,(GameState){0});
    if(!paused && s->states.depth==2) state_pop(&s->states);
}
void session_tick(Session *s,float dt) {
    timers_tick(&s->timers,dt,&s->events);
    event_dispatch(&s->events);
    state_tick(&s->states,dt);
}
