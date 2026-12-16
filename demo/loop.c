#define WIN32_LEAN_AND_MEAN
#include "loop.h"
#include "stats.h"
#include "input.h"
#include "snapshot.h"

int run_demo(HWND win,int show,Physics *physics,World *w,Renderer *r,Jobs *jobs,
             const unsigned ids[LAMPS],Camera cam,unsigned width,unsigned height) {
    LARGE_INTEGER freq,last,now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&last);
    ShowWindow(win,show);
    float t=0,accumulator=0;
    bool paused=false;
    for(;;) {
        MSG m;
        while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) {
            if(m.message==WM_QUIT) return 0;
            if(m.message==WM_KEYDOWN && !(m.lParam&(1L<<30))) {
                if(m.wParam==VK_SPACE) paused=!paused;
                if(m.wParam==VK_F5 || m.wParam==VK_F9) {
                    bool save=m.wParam==VK_F5;
                    if(!snapshot(w,&cam,save)) {
                        MessageBoxW(win,L"Cannot save or load quick.s3scene",L"S3DE",MB_ICONWARNING);
                    } else if(!save) {
                        if(!physics_sync(physics)) return 1;
                        accumulator=0;
                        paused=true;
                        t=w->box[ids[0]].yaw/.7f;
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
            if(!renderer_resize(r,width,height)) return 1;
        }
        QueryPerformanceCounter(&now);
        double elapsed=(double)(now.QuadPart-last.QuadPart)/freq.QuadPart;
        float dt=fminf(.05f,(float)elapsed);
        last=now;
        if(GetForegroundWindow()==win) fly(&cam,dt);
        if(!paused) {
            accumulator+=dt;
            while(accumulator>=PHYSICS_DT) {
                physics_step(physics,(Vec3){0,-12,0});
                accumulator-=PHYSICS_DT;
            }
            t+=dt;
            animate(w,ids,t);
        }
        if(!render_camera(r,w,jobs,cam)) return 1;
        update_title(win,renderer_stats(r),elapsed);
    }
}
