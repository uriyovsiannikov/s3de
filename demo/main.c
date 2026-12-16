#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include "input.h"
#include "scene.h"
#include "flight.h"
#include "loop.h"
#include "alpine/run.h"

int run_harbor(HWND,int,Arena *,Renderer *,World *,Jobs *,bool);

static LRESULT CALLBACK window_proc(HWND window,UINT msg,WPARAM key,LPARAM param) {
    if(msg==WM_DPICHANGED) {
        RECT *area=(RECT*)param;
        SetWindowPos(window,NULL,area->left,area->top,area->right-area->left,area->bottom-area->top,
                     SWP_NOZORDER|SWP_NOACTIVATE);
        return 0;
    }
    input_event(window,msg,param);
    if(msg==WM_CLOSE || (msg==WM_KEYDOWN && key==VK_ESCAPE)) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window,msg,key,param);
}

int WINAPI WinMain(HINSTANCE app,HINSTANCE prev,LPSTR args,int show) {
    (void)prev;
    bool harbor=strstr(args,"--harbor")!=NULL;
    bool valley=harbor || !strstr(args,"--meridian");
    bool smoke=strstr(args,"--smoke")!=NULL;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc={.hInstance=app,.lpfnWndProc=window_proc,.lpszClassName=L"S3DE",
        .hCursor=LoadCursorW(NULL,MAKEINTRESOURCEW(32512))};
    if(!RegisterClassW(&wc)) return 1;
    HWND win=CreateWindowExW(0,wc.lpszClassName,L"S3DE  /  Forward+     WASD   Q/E   Space   Esc",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,720,NULL,NULL,app,NULL);
    if(!win || !input_init(win)) return 1;
    Arena a;
    if(!arena_init(&a,(valley?9:4)*1024*1024)) return 1;
    World *w=world_create(&a);
    Jobs *jobs=jobs_create(&a,4);
    unsigned width=1280,height=720;
    Renderer *r=renderer_create(&a,win,width,height);
    int status=1;
    if(!r || !w || !jobs) goto end;
    renderer_gpu_culling(r,true);
    if(harbor) {
        status=run_harbor(win,show,&a,r,w,jobs,smoke);
        goto end;
    }
    if(valley) {
        status=run_valley(win,show,&a,r,w,jobs,smoke);
        goto end;
    }
    unsigned ids[LAMPS];
    if(!scene(r,w,ids)) goto end;
    Physics *physics=physics_create(&a,w);
    if(!physics) goto end;
    Camera cam={{0,2.25f,-4},0,.11f};
    if(smoke) {
        for(unsigned i=0;i<4;i++) {
            if(i==2 && !renderer_resize(r,801,449)) goto end;
            for(unsigned tick=0;tick<24;tick++) physics_step(physics,(Vec3){0,-12,0});
            animate(w,ids,i*.2f);
            if(!flight_frame(r,w,i*.2f)) goto end;
            cam.yaw+=.15f;
            if(!render_camera(r,w,jobs,cam) || !renderer_stats(r).visible) goto end;
        }
        status=0;
        goto end;
    }
    status=run_demo(win,show,physics,w,r,jobs,ids,cam,width,height);
end:
    if(status && !smoke) MessageBoxW(win,L"Check Direct3D 11, shader files and the assets folder next to S3DE.exe.",L"S3DE",MB_ICONERROR);
    if(!valley) demo_unload();
    renderer_destroy(r);
    jobs_stop(jobs);
    arena_free(&a);
    DestroyWindow(win);
    return status;
}
