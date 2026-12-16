#include "core/window.h"
#include "assets/assets.h"
#include "ui/ui.h"

static int run(Editor *e,int show) {
    preferences_load(e);
    if(e->map_test) return test_maps(e)?0:1;
    if(e->samples) return samples(e,L"Samples")?0:1;
    if(e->window_test) return window_test(e)?0:1;
    if(e->smoke) return editor_smoke(e)?0:1;
    restore_windows(e);
    home(e,HOME_PAGE,0);
    show_editor(e,show);
    LARGE_INTEGER last,now,hz;
    QueryPerformanceFrequency(&hz);
    QueryPerformanceCounter(&last);
    ULONGLONG period=GetTickCount64(),poll=period;
    e->autosave=period+60000;
    while(message_loop(e)) {
        if(e->page || IsIconic(e->window)) { WaitMessage(); continue; }
        QueryPerformanceCounter(&now);
        float dt=fminf(.05f,(float)(now.QuadPart-last.QuadPart)/hz.QuadPart);
        last=now;
        if(!draw_view(e,dt)) return 1;
        ULONGLONG tick=GetTickCount64();
        e->frames++;
        if(tick-period>=400) {
            e->ms=(float)(tick-period)/e->frames;
            e->fps=1000/e->ms;
            e->frames=0;
            period=tick;
            InvalidateRect(e->window,NULL,FALSE);
        }
        if(tick-poll>=1200) { asset_poll(e); autosave(e); poll=tick; }
    }
    save_placement(e);
    layout_save(e);
    return 0;
}
int WINAPI WinMain(HINSTANCE app,HINSTANCE prev,LPSTR args,int show) {
    (void)prev;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    static Editor editor;
    Editor *e=&editor;
    e->map_test=strstr(args,"--maps-test")!=NULL;
    e->samples=strstr(args,"--samples")!=NULL;
    e->window_test=strstr(args,"--window-test")!=NULL;
    e->smoke=e->map_test || e->samples || e->window_test || strstr(args,"--smoke")!=NULL;
    wchar_t exe[260];
    if(!GetModuleFileNameW(NULL,exe,260) || !file_root(e->exe,exe) ||
       !arena_init(&e->memory,32*1024*1024) || !open_window(e,app)) return 1;
    Renderer *gpu=renderer_create(&e->memory,e->smoke && !e->window_test?NULL:e->view,e->viewport.w,e->viewport.h);
    int status=1;
    if(gpu && editor_init(e,gpu) && pass_init(e) && file_join(e->scene.root,e->exe,L"Workspace")) {
        CreateDirectoryW(e->scene.root,NULL);
        refresh_files(e);
        e->main_canvas=canvas_create(e,e->smoke && !e->window_test?NULL:e->window);
        if(e->main_canvas) status=run(e,show);
    }
    if(status && !e->smoke) MessageBoxW(e->window,L"Could not initialize or render the scene.",L"S3DE Editor",MB_ICONERROR);
    sim_end(&e->sim);
    generated_close(&e->play);
    generated_close(&e->scene);
    stage_clear(&e->scene);
    if(e->play.library!=e->scene.library) stage_clear(&e->play);
    jobs_stop(e->jobs);
    close_windows(e);
    canvas_free(e->main_canvas);
    e->main_canvas=NULL;
    pass_free(e);
    renderer_destroy(gpu);
    fonts(e,false);
    DestroyWindow(e->window);
    arena_free(&e->memory);
    return status;
}
