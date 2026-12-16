#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include "s3de.h"

static LRESULT CALLBACK window_proc(HWND window,UINT msg,WPARAM key,LPARAM param) {
    if(msg==WM_CLOSE || (msg==WM_KEYDOWN && key==VK_ESCAPE)) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window,msg,key,param);
}
#include "scene.h"
static int down(int k) { return (GetAsyncKeyState(k)&0x8000)!=0; }

int WINAPI WinMain(HINSTANCE app,HINSTANCE prev,LPSTR args,int show) {
    (void)prev;
    bool smoke=strstr(args,"--smoke")!=NULL;
    SetProcessDPIAware();
    WNDCLASSW wc={.hInstance=app,.lpfnWndProc=window_proc,.lpszClassName=L"S3DE",
        .hCursor=LoadCursorW(NULL,MAKEINTRESOURCEW(32512))};
    if(!RegisterClassW(&wc)) return 1;
    HWND win=CreateWindowExW(0,wc.lpszClassName,L"S3DE  /  Forward+     WASD   Q/E   Space   Esc",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,720,NULL,NULL,app,NULL);
    if(!win) return 1;
    Arena a;
    if(!arena_init(&a,2*1024*1024)) return 1;
    World *w=world_create(&a);
    Jobs *jobs=jobs_create(&a,4);
    unsigned width=1280,height=720;
    Renderer *r=renderer_create(&a,win,width,height);
    int status=1;
    if(!r || !w || !jobs) goto end;
    unsigned ids[LAMPS];
    scene(w,ids);
    Vec3 cam={0,4,-6};
    if(smoke) {
        animate(w,ids,0);
        status=render(r,w,jobs,cam)?0:1;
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
            if(m.message==WM_KEYDOWN && m.wParam==VK_SPACE && !(m.lParam&(1L<<30))) paused=!paused;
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
        float dt=fminf(.05f,(float)(now.QuadPart-last.QuadPart)/freq.QuadPart);
        last=now;
        if(GetForegroundWindow()==win) {
            cam.x+=(down('D')-down('A'))*dt*7;
            cam.y+=(down('E')-down('Q'))*dt*7;
            cam.z+=(down('W')-down('S'))*dt*7;
        }
        if(!paused) t+=dt;
        animate(w,ids,t);
        if(!render(r,w,jobs,cam)) goto end;
    }
end:
    if(status && !smoke) MessageBoxW(win,L"Check Direct3D 11 and forward.hlsl next to S3DE.exe.",L"S3DE",MB_ICONERROR);
    renderer_destroy(r);
    jobs_stop(jobs);
    arena_free(&a);
    DestroyWindow(win);
    return status;
}
