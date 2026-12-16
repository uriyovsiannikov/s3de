#define WIN32_LEAN_AND_MEAN
#include "../input.h"
#include "harbor.h"
#include <wchar.h>

static void reset_view(Harbor *h) {
    h->camera=harbor_view();
    h->camera.position=regions_local(h->land,(GlobalPoint){29.7,4.2,23});
}
static void tour(Harbor *h) {
    float a=h->time*.19f;
    GlobalPoint p={27+4*cosf(a),5+2*sinf(a),29+11*sinf(a)};
    h->camera.position=regions_local(h->land,p);
    h->camera.yaw=atan2f((float)(31-p.x),(float)(47-p.z));
    h->camera.pitch=-.11f;
}
int run_harbor(HWND win,int show,Arena *arena,Renderer *gpu,World *w,Jobs *jobs,bool smoke) {
    Harbor h;
    int result=1;
    ResolutionPolicy policy={.6875f,1,16.6f};
    if(!harbor_create(&h,arena,gpu,w,jobs) || !renderer_resolution(gpu,&policy)) goto done;
    if(!smoke) ShowWindow(win,show);
    LARGE_INTEGER last,now,hz;
    QueryPerformanceFrequency(&hz);
    QueryPerformanceCounter(&last);
    unsigned frames=0;
    ULONGLONG next=GetTickCount64();
    bool flyby=false,adaptive=true;
    for(;;) {
        MSG m;
        while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) {
            if(m.message==WM_QUIT) { result=0; goto done; }
            if(m.message==WM_KEYDOWN && !(m.lParam&(1L<<30))) {
                if(m.wParam=='N') h.night=!h.night;
                if(m.wParam=='C') flyby=!flyby;
                if(m.wParam==VK_HOME) { flyby=false; reset_view(&h); }
                if(m.wParam==VK_F2) {
                    adaptive=!adaptive;
                    if(!renderer_resolution(gpu,adaptive?&policy:NULL)) goto done;
                }
            }
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        RECT rect;
        GetClientRect(win,&rect);
        if(smoke) {
            rect.right=h.frame<6?960:801;
            rect.bottom=h.frame<6?540:449;
            h.night=h.frame>=6;
            if(h.frame==8) h.camera.position.x=131;
            if(h.frame>=12 && !regions_busy(h.land)) reset_view(&h);
        } else if(IsIconic(win) || !rect.right || !rect.bottom) { WaitMessage(); continue; }
        if(!renderer_resize(gpu,rect.right,rect.bottom)) break;
        QueryPerformanceCounter(&now);
        float dt=smoke?1.f/60:fminf(.05f,(float)(now.QuadPart-last.QuadPart)/hz.QuadPart);
        last=now;
        if(flyby) tour(&h);
        else if(!smoke && GetForegroundWindow()==win) {
            input_poll(&controls,0);
            control_camera(&h.camera,dt,false);
        }
        if(!harbor_frame(&h,dt)) break;
        if(smoke) {
            if(h.frame>240) break;
            if(h.frame>=18 && !regions_busy(h.land) && !regions_origin(h.land).x && h.levels>=2) {
                result=renderer_stats(gpu).submitted>2000?0:1;
                break;
            }
        }
        frames++;
        ULONGLONG tick=GetTickCount64();
        if(tick-next>=500) {
            wchar_t title[192];
            swprintf(title,192,L"S3DE   /   Harbor    %u FPS    %.0f%%    %u LOD    C tour   N night   F2 scale   Home reset",
                     (unsigned)(1000*frames/(tick-next)),100*renderer_scale(gpu),h.levels);
            SetWindowTextW(win,title);
            next=tick;
            frames=0;
        }
    }
done:
    harbor_destroy(&h);
    return result;
}
