#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include "input.h"
#include "scene.h"
#include "stats.h"
#include "snapshot.h"

static LRESULT CALLBACK window_proc(HWND window,UINT msg,WPARAM key,LPARAM param) {
    input_event(window,msg,param);
    if(msg==WM_CLOSE || (msg==WM_KEYDOWN && key==VK_ESCAPE)) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window,msg,key,param);
}

int WINAPI WinMain(HINSTANCE app,HINSTANCE prev,LPSTR args,int show) {
    (void)prev;
    bool smoke=strstr(args,"--smoke")!=NULL;
    SetProcessDPIAware();
    WNDCLASSW wc={.hInstance=app,.lpfnWndProc=window_proc,.lpszClassName=L"S3DE",
        .hCursor=LoadCursorW(NULL,MAKEINTRESOURCEW(32512))};
    if(!RegisterClassW(&wc)) return 1;
    HWND win=CreateWindowExW(0,wc.lpszClassName,L"S3DE  /  Forward+     WASD   Q/E   Space   Esc",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,720,NULL,NULL,app,NULL);
    if(!win || !input_init(win)) return 1;
    Arena a;
    if(!arena_init(&a,2*1024*1024)) return 1;
    World *w=world_create(&a);
    Jobs *jobs=jobs_create(&a,4);
    unsigned width=1280,height=720;
    Renderer *r=renderer_create(&a,win,width,height);
    int status=1;
    if(!r || !w || !jobs) goto end;
    unsigned ids[LAMPS];
    if(!scene(r,w,ids)) goto end;
    Camera cam={{0,5,-6},0,-.23f};
    if(smoke) {
        for(unsigned i=0;i<4;i++) {
            if(i==2 && !renderer_resize(r,801,449)) goto end;
            animate(w,ids,i*.2f);
            cam.yaw+=.15f;
            if(!render_camera(r,w,jobs,cam) || !renderer_stats(r).visible) goto end;
        }
        status=0;
        goto end;
    }
    LARGE_INTEGER freq,last,now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&last);
    ShowWindow(win,show);
    float t=0;
    bool paused=false;
    for(;;) {
        MSG m;
        while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) {
            if(m.message==WM_QUIT) { status=0; goto end; }
            if(m.message==WM_KEYDOWN && !(m.lParam&(1L<<30))) {
                if(m.wParam==VK_SPACE) paused=!paused;
                if(m.wParam==VK_F5 || m.wParam==VK_F9) {
                    bool save=m.wParam==VK_F5;
                    if(!snapshot(w,&cam,save)) {
                        MessageBoxW(win,L"Cannot save or load quick.s3scene",L"S3DE",MB_ICONWARNING);
                    } else if(!save) {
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
            if(!renderer_resize(r,width,height)) goto end;
        }
        QueryPerformanceCounter(&now);
        double elapsed=(double)(now.QuadPart-last.QuadPart)/freq.QuadPart;
        float dt=fminf(.05f,(float)elapsed);
        last=now;
        if(GetForegroundWindow()==win) fly(&cam,dt);
        if(!paused) {
            t+=dt;
            animate(w,ids,t);
        }
        if(!render_camera(r,w,jobs,cam)) goto end;
        update_title(win,renderer_stats(r),elapsed);
    }
end:
    if(status && !smoke) MessageBoxW(win,L"Check Direct3D 11, shader files and the assets folder next to S3DE.exe.",L"S3DE",MB_ICONERROR);
    renderer_destroy(r);
    jobs_stop(jobs);
    arena_free(&a);
    DestroyWindow(win);
    return status;
}
