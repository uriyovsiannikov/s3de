#define WIN32_LEAN_AND_MEAN
#include "run.h"
#include "life.h"
#include "../input.h"
#include "../console.h"
#include "../effects.h"
#include "../diagnostics.h"
#include <wchar.h>

int run_valley(HWND win,int show,Arena *arena,Renderer *r,World *w,Jobs *jobs,bool smoke) {
    Valley valley;
    Camera cam=viewpoint();
    if(!valley_create(&valley,arena,r,w)) return 1;
    Life life={.valley=&valley};
    if(!figure_build(w,&life.player,false) || !herd_create(&life,arena,w) ||
       !props_create(&life,arena,w)) return 1;
    player_reset(&life,&cam);
    if(!smoke) ambience_start(&life,arena);
    bool jump=false;
    int result=1;
    Diagnostics debug={0};
    RenderSettings settings=render_defaults();
    Hud hud={.renderer=r,.settings=&settings,.preset=1,.valley=true};
    if(!smoke) ShowWindow(win,show);
    LARGE_INTEGER now,last,freq;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&last);
    unsigned frame=0;
    ULONGLONG next=0;
    for(;;) {
        MSG m;
        while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) {
            if(m.message==WM_QUIT) { result=0; break; }
            if(hud_event(&hud,&m,GetDpiForWindow(win))) continue;
            if(m.message==WM_KEYDOWN && !(m.lParam&(1L<<30))) {
                WPARAM k=m.wParam;
                effects_key(r,&settings,k);
                if(k==VK_F1 || k==VK_F4) diagnostic_key(&debug,r,k);
                if(k=='P') hud.paused=!hud.paused;
                if(k==VK_SPACE) jump=true;
                if(k=='F') life.flying=!life.flying;
                if(k=='V') life.first_person=!life.first_person;
                if(k=='T') valley.time+=37.4f;
                if(k=='R') valley.weather+=3.14159265f;
                if(k==VK_HOME) { player_reset(&life,&cam); valley.time=valley.weather=0; }
            }
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        if(!result) break;
        RECT area;
        GetClientRect(win,&area);
        if(!smoke && (IsIconic(win) || !area.right || !area.bottom)) { WaitMessage(); continue; }
        if(smoke) {
            area.right=frame<2?960:801;
            area.bottom=frame<2?540:449;
            if(frame==1) life.first_person=true;
            if(frame==2) { life.flying=true; cam.position.x=128; valley.time=185; }
        }
        if(!renderer_resize(r,area.right,area.bottom)) break;
        QueryPerformanceCounter(&now);
        float dt=fminf(.05f,(float)(now.QuadPart-last.QuadPart)/freq.QuadPart);
        last=now;
        if(smoke) dt=1.f/30;
        if(hud.paused) dt=0;
        Vec3 walk={0};
        if(!smoke && !hud.console && !hud.menu && GetForegroundWindow()==win) {
            input_poll(&controls,0);
            walk=control_camera(&cam,life.flying?dt*2:dt,!life.flying);
        }
        if(smoke && frame<2) walk.z=4;
        player_step(&life,w,&cam,walk,jump && dt>0,dt);
        jump=false;
        if(!props_step(&life,w,jobs,dt)) break;
        herd_step(&life,w,dt);
        life.time+=dt;
        if(!valley_frame(&valley,r,w,jobs,cam,dt)) break;
        ambience_tick(&life,cam,dt);
        hud.profile=debug.timing;
        ui_overlay(r,hud_draw,&hud,GetDpiForWindow(win));
        if(!render_camera(r,w,jobs,cam)) break;
        hud.mouse.clicked=false;
        if(smoke && ++frame>=4 && !terrain_busy(valley.terrain) && !valley.foliage.thread) {
            result=renderer_stats(r).submitted>100?0:1;
            break;
        }
        if(GetTickCount64()>=next) {
            next=GetTickCount64()+400;
            wchar_t title[128];
            FrameStats s=renderer_stats(r);
            swprintf(title,128,L"S3DE   /   Living Valley    %u tiles    %u instances    %u draws    %.1f ms",
                     terrain_tiles(valley.terrain),s.submitted,s.draws,1000*dt);
            SetWindowTextW(win,title);
        }
    }
    audio_close(life.device);
    background_join(&valley.foliage);
    terrain_clear(valley.terrain,r,w);
    return result;
}
