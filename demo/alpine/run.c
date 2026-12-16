#define WIN32_LEAN_AND_MEAN
#include "run.h"
#include "../input.h"
#include "../console.h"
#include "../effects.h"
#include "../diagnostics.h"
#include <wchar.h>

int run_valley(HWND win,int show,Arena *arena,Renderer *r,World *w,Jobs *jobs,bool smoke) {
    Valley valley;
    Camera cam=viewpoint();
    if(!valley_create(&valley,arena,r,w)) return 1;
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
                if(k=='P' || k==VK_SPACE) hud.paused=!hud.paused;
                if(k=='T') valley.time+=37.4f;
                if(k=='R') valley.weather+=3.14159265f;
                if(k==VK_HOME) { cam=viewpoint(); valley.time=valley.weather=0; }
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
            if(frame==2) { cam.position.x=128; valley.time=185; }
        }
        if(!renderer_resize(r,area.right,area.bottom)) break;
        QueryPerformanceCounter(&now);
        float dt=fminf(.05f,(float)(now.QuadPart-last.QuadPart)/freq.QuadPart);
        last=now;
        if(!smoke && !hud.console && !hud.menu && GetForegroundWindow()==win) {
            input_poll(&controls,0);
            control_camera(&cam,dt*2,false);
            float floor=alpine_height(cam.position.x,cam.position.z,&valley.seed);
            cam.position.y=fmaxf(cam.position.y,fmaxf(0,floor)+1.55f);
        }
        if(!valley_frame(&valley,r,w,jobs,cam,hud.paused?0:dt)) break;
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
            swprintf(title,128,L"S3DE   /   Alpine    %u tiles    %u instances    %u draws    %.1f ms",
                     terrain_tiles(valley.terrain),s.submitted,s.draws,1000*dt);
            SetWindowTextW(win,title);
        }
    }
    background_join(&valley.foliage);
    terrain_clear(valley.terrain,r,w);
    return result;
}
