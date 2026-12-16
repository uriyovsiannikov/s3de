#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include "s3de/runtime.h"
#include "s3de/launch.h"
#include <stdio.h>
#ifdef S3_LAUNCHER
#include "../demo/launcher.h"
#elif defined(S3_SAMPLES)
extern const StageDriver sample_driver;
#endif
static LRESULT CALLBACK proc(HWND window,UINT msg,WPARAM key,LPARAM data) {
    static POINT last;
    Simulation *s=(Simulation*)GetWindowLongPtrW(window,GWLP_USERDATA);
    if(msg==WM_RBUTTONDOWN) {
        last=(POINT){GET_X_LPARAM(data),GET_Y_LPARAM(data)};
        SetCapture(window);
    }
    if(msg==WM_RBUTTONUP && GetCapture()==window) ReleaseCapture();
    if(s && msg==WM_MOUSEMOVE && GetCapture()==window) {
        POINT p={GET_X_LPARAM(data),GET_Y_LPARAM(data)};
        game_look(s,p.x-last.x,p.y-last.y);
        last=p;
    }
    if(msg==WM_CLOSE || (msg==WM_KEYDOWN && key==VK_ESCAPE)) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(window,msg,key,data);
}
int WINAPI WinMain(HINSTANCE app,HINSTANCE prev,LPSTR args,int show) {
    (void)prev;
    bool test=strstr(args,"--smoke")!=NULL;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc={.hInstance=app,.lpfnWndProc=proc,.lpszClassName=L"S3DE Player",
        .hIcon=LoadIconW(app,MAKEINTRESOURCEW(1)),.hCursor=LoadCursorW(NULL,IDC_ARROW)};
    if(!RegisterClassW(&wc)) return 1;
    HWND win=CreateWindowW(wc.lpszClassName,L"S3DE",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,
        CW_USEDEFAULT,1280,720,NULL,NULL,app,NULL);
    Arena a;
    if(!win || !arena_init(&a,32*1024*1024)) return 1;
    Document *d=TAKE(&a,Document,1);
    static Stage stage;
    stage=(Stage){.world=world_create_limit(&a,OBJECTS),.arena=&a};
#ifdef S3_SAMPLES
    stage.driver=&sample_driver;
#endif
    stage.jobs=jobs_create(&a,4);
    wchar_t exe[260],file[260];
    DWORD length=GetModuleFileNameW(NULL,exe,260);
    if(!length || length>=260 || !file_root(stage.root,exe)) return 1;
    wchar_t *ext=wcsrchr(exe,L'.');
    if(!ext || ext-exe>=253) return 1;
    wcscpy(ext,L".s3pak");
    if(GetFileAttributesW(exe)!=INVALID_FILE_ATTRIBUTES && !project_mount(exe)) return 1;
    Launch launch;
    if(!file_join(file,stage.root,L"Settings\\Launch.s3config")) return 1;
    if(save_read(file,LAUNCH_VERSION,&launch,sizeof(launch))) {
        if(launch.title[47] || launch.company[47] || launch.version[23]) return 1;
        SetWindowTextW(win,launch.title);
        stage.scene_numbers=launch.scenes;
        stage.disable_reload=!launch.hot_reload;
        if(!test && launch.console && AllocConsole()) {
            freopen("CONOUT$","w",stdout);
            freopen("CONOUT$","w",stderr);
            wprintf(L"%ls %ls   %ls\n",launch.title,launch.version,launch.company);
        }
    } else if(project_mounted()) return 1;
    Renderer *gpu=stage.gpu=renderer_create(&a,win,1280,720);
    static Simulation sim;
    Project project;
    unsigned active=UINT32_MAX;
    const char *map=strstr(args,"--scene=");
    if(map) {
        char *end;
        unsigned long n=strtoul(map+8,&end,10);
        if(n<1 || n>MAPS || (*end && *end!=' ')) return 1;
        active=(unsigned)n-1;
    }
    int result=1;
    bool paused=false;
    if(!gpu || !stage.world || !stage.jobs || !d) goto done;
#ifdef S3_LAUNCHER
    if(strstr(args,"--samples")) {
        result=sample_project(&stage,d,stage.root,L"Samples")?0:1;
        goto done;
    }
    if(!launch_scene(&stage,args,file,&active)) goto done;
#else
    if(!file_join(file,stage.root,L"game.s3project")) goto done;
#endif
    if(!open_document(file,&project,&active,d) || (map && active+1!=strtoul(map+8,NULL,10)) || !game_begin(&sim,&stage,d,&project,active)) goto done;
    SetWindowLongPtrW(win,GWLP_USERDATA,(LONG_PTR)&sim);
    if(!test) ShowWindow(win,show);
    const char *expected=strstr(args,"--expect-scene=");
    unsigned frames=0;
    ULONGLONG last=GetTickCount64();
    for(;;) {
        MSG m;
        while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)) {
            if(m.message==WM_QUIT) { result=0; goto done; }
            if(m.message==WM_KEYDOWN && !(m.lParam&(1L<<30))) {
#ifdef S3_LAUNCHER
                launcher_key(win,&sim,(unsigned)m.wParam,&paused);
#endif
                generated_key(&stage,(unsigned)m.wParam);
            }
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        RECT rect;
        GetClientRect(win,&rect);
        if(IsIconic(win) || !rect.right || !rect.bottom) { WaitMessage(); continue; }
        ULONGLONG now=GetTickCount64();
        float dt=test?1.f/60:fminf(.05f,(now-last)*.001f);
        if(!renderer_resize(gpu,rect.right,rect.bottom) ||
           !game_frame(&sim,d->camera,paused?0:dt,!test && GetForegroundWindow()==win,true)) break;
        last=now;
        if(test && ++frames>=8) {
            result=expected && sim.active+1!=strtoul(expected+15,NULL,10);
            break;
        }
    }
done:
    sim_end(&sim);
    generated_close(&stage);
    stage_clear(&stage);
    jobs_stop(stage.jobs);
    renderer_destroy(gpu);
    arena_free(&a);
    project_unmount();
    DestroyWindow(win);
    return result;
}
