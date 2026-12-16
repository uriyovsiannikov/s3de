#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "play.h"
#include "project.h"
static LRESULT CALLBACK proc(HWND window,UINT msg,WPARAM key,LPARAM data) {
    if(msg==WM_CLOSE || (msg==WM_KEYDOWN && key==VK_ESCAPE)) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(window,msg,key,data);
}
int WINAPI WinMain(HINSTANCE app,HINSTANCE prev,LPSTR args,int show) {
    (void)prev;
    bool test=strstr(args,"--smoke")!=NULL;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc={.hInstance=app,.lpfnWndProc=proc,.lpszClassName=L"S3DE Player",
        .hCursor=LoadCursorW(NULL,IDC_ARROW)};
    if(!RegisterClassW(&wc)) return 1;
    HWND win=CreateWindowW(wc.lpszClassName,L"S3DE",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,
        CW_USEDEFAULT,1280,720,NULL,NULL,app,NULL);
    Arena a;
    if(!win || !arena_init(&a,32*1024*1024)) return 1;
    Document *d=TAKE(&a,Document,1);
    static Stage stage;
    stage=(Stage){.world=world_create_limit(&a,OBJECTS),.arena=&a};
    stage.jobs=jobs_create(&a,4);
    Renderer *gpu=stage.gpu=renderer_create(&a,win,1280,720);
    wchar_t exe[260],file[260];
    static Simulation sim;
    Project project;
    unsigned active=UINT32_MAX;
    int result=1;
    if(!gpu || !stage.world || !GetModuleFileNameW(NULL,exe,260) ||
       !file_root(stage.root,exe) || !file_join(file,stage.root,L"game.s3project") ||
       !open_document(file,&project,&active,d) || !stage_apply(&stage,d) || !sim_start(&sim,&stage,d)) goto done;
    if(!test) ShowWindow(win,show);
    ULONGLONG last=GetTickCount64();
    for(;;) {
        MSG m;
        while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) {
            if(m.message==WM_QUIT) { result=0; goto done; }
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        RECT rect;
        GetClientRect(win,&rect);
        if(IsIconic(win) || !rect.right || !rect.bottom) { WaitMessage(); continue; }
        ULONGLONG now=GetTickCount64();
        Environment env=environment(d,sim.tick*PHYSICS_DT);
        if(!sim_step(&sim,test?1.f/60:(now-last)*.001f) ||
           !renderer_resize(gpu,rect.right,rect.bottom) || !renderer_environment(gpu,&env) ||
           !render_camera(gpu,stage.world,NULL,d->camera)) break;
        last=now;
        if(test && sim.tick>=8) { result=0; break; }
    }
done:
    sim_end(&sim);
    generated_close(&stage);
    jobs_stop(stage.jobs);
    renderer_destroy(gpu);
    arena_free(&a);
    DestroyWindow(win);
    return result;
}
