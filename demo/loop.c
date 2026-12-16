#define WIN32_LEAN_AND_MEAN
#include "loop.h"
#include "stats.h"
#include "input.h"
#include "player.h"
#include "effects.h"
#include "diagnostics.h"
#include "snapshot.h"
#include "session.h"
#include "flight.h"
#include "console.h"

int run_demo(HWND win,int show,Physics *physics,World *w,Renderer *r,Jobs *jobs,
             const unsigned ids[LAMPS],Camera cam,unsigned width,unsigned height) {
    LARGE_INTEGER freq,last,now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&last);
    ShowWindow(win,show);
    Session session={0};
    session_start(&session);
    float accumulator=0;
    bool paused=false;
    Diagnostics diagnostics={0};
    Player player={0};
    RenderSettings effects=render_defaults();
    Hud hud={.renderer=r,.settings=&effects,.preset=1};
    for(;;) {
        MSG m;
        while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) {
            if(m.message==WM_QUIT) { module_close(&session.module); return 0; }
            if(hud_event(&hud,&m,GetDpiForWindow(win))) continue;
            if(m.message==WM_KEYDOWN && !(m.lParam&(1L<<30))) {
                diagnostic_key(&diagnostics,r,m.wParam);
                effects_key(r,&effects,m.wParam);
                if(m.wParam=='F') toggle_walk(&player,cam);
                if(m.wParam=='P' || (m.wParam==VK_SPACE && !player.walking)) paused=!paused;
                if(m.wParam==VK_SPACE && player.walking) player.jump=true;
                if(m.wParam==VK_F5 || m.wParam==VK_F9) {
                    bool save=m.wParam==VK_F5;
                    if(!snapshot(w,&cam,save)) {
                        MessageBoxW(win,L"Cannot save or load quick.s3scene",L"S3DE",MB_ICONWARNING);
                    } else if(!save) {
                        if(!physics_sync(physics)) goto error;
                        player=(Player){0};
                        accumulator=0;
                        paused=true;
                        session.time=w->box[ids[0]].yaw/.7f;
                    }
                }
            }
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        RECT area;
        GetClientRect(win,&area);
        if(IsIconic(win) || !area.right || !area.bottom) { WaitMessage(); continue; }
        if(width!=(unsigned)area.right || height!=(unsigned)area.bottom) {
            width=area.right; height=area.bottom;
            if(!renderer_resize(r,width,height)) goto error;
        }
        QueryPerformanceCounter(&now);
        double elapsed=(double)(now.QuadPart-last.QuadPart)/freq.QuadPart;
        float dt=fminf(.05f,(float)elapsed);
        last=now;
        Vec3 walk={0};
        if(!hud.console && !hud.menu && GetForegroundWindow()==win) {
            input_poll(&controls,0);
            if(controls.pressed&(1u<<WALK)) toggle_walk(&player,cam);
            if(controls.pressed&(1u<<PAUSE_GAME)) paused=!paused;
            if(player.walking && (controls.pressed&(1u<<JUMP))) player.jump=true;
            walk=control_camera(&cam,dt,player.walking);
        }
        session_pause(&session,paused);
        session_tick(&session,dt);
        if(!paused) {
            accumulator+=dt;
            while(accumulator>=PHYSICS_DT) {
                physics_step(physics,(Vec3){0,-12,0});
                accumulator-=PHYSICS_DT;
            }
            animate(w,ids,session.time);
        }
        advance_player(&player,&cam,physics,walk,dt);
        diagnostic_draw(&diagnostics,r,physics,win);
        hud.paused=paused;
        hud.walking=player.walking;
        hud.profile=diagnostics.timing;
        ui_overlay(r,hud_draw,&hud,GetDpiForWindow(win));
        demo_refresh(r);
        if(!flight_frame(r,w,session.time)) goto error;
        if(!render_camera(r,w,jobs,cam)) goto error;
        hud.mouse.clicked=false;
        if(!diagnostics.timing) update_title(win,renderer_stats(r),elapsed,physics,cam,player.walking);
    }
error:
    module_close(&session.module);
    return 1;
}
