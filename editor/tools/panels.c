#include "../ui/ui.h"
#include <psapi.h>
void landscape_panel(Editor *,Area);
void script_panel(Editor *,Area);

static void profiler(Editor *e,Area a) {
    const wchar_t *names[]={L"Shadows",L"Depth",L"Lighting",L"Shading",L"Post FX"};
    Timeline t=renderer_timeline(e->scene.gpu);
    int x=a.x+13,y=a.y+8,width=max(48,min(360,a.w-520));
    for(unsigned i=0;i<PASS_COUNT;i++,y+=23) {
        text_at(e,x,y,72,names[i],TEXT);
        round_box(e,(Area){x+84,y+9,width,7},BASE,3);
        int pixels=(int)fmin(width,t.gpu[i]*width/6);
        if(pixels>0) round_box(e,(Area){x+84,y+9,pixels,7},ACCENT,3);
        wchar_t stat[96];
        swprintf(stat,96,L"GPU %.2f   CPU %.2f ms",t.gpu[i],t.cpu[i]);
        text_at(e,x+width+99,y,186,stat,DIM);
    }
    PROCESS_MEMORY_COUNTERS p={0};
    GetProcessMemoryInfo(GetCurrentProcess(),&p,sizeof(p));
    VideoMemory video={0};
    renderer_video_memory(e->scene.gpu,&video);
    wchar_t info[120];
    int left=a.w<510?x:x+width+302,top=a.w<510?y:a.y+8;
    swprintf(info,120,L"RAM   %.1f MiB",p.WorkingSetSize/1048576.);
    text_at(e,left,top,230,info,TEXT);
    swprintf(info,120,L"VRAM   %.1f / %.0f MiB",video.usage/1048576.,video.budget/1048576.);
    text_at(e,left,top+24,230,info,TEXT);
    swprintf(info,120,L"Arenas   %.1f MiB",arena_stats().bytes/1048576.);
    text_at(e,left,top+48,230,info,DIM);
    FrameStats stats=renderer_stats(e->scene.gpu);
    swprintf(info,120,L"%u visible   /   %u submitted",stats.visible,stats.submitted);
    text_at(e,left,top+72,230,info,DIM);
}
static void materials(Editor *e,Area a) {
    if(!current(e)) { text_at(e,a.x+14,a.y+12,a.w-24,L"Select a mesh to edit its material.",DIM); return; }
    int x=a.x+12,y=a.y+9;
    int ids[]={12,13,14,15,16,17,70,71,72,73};
    const wchar_t *names[]={L"Red",L"Green",L"Blue",L"Metallic",L"Roughness",L"Emission",
        L"Clear coat",L"Coat rough.",L"Anisotropy",L"Subsurface"};
    int cols=max(1,min(5,(a.w-12)/151));
    for(int i=0;i<10;i++) {
        int left=x+i%cols*151,top=y+((i/cols)-e->scroll[MATERIALS])*33;
        if(top<y || top+25>a.y+a.h) continue;
        text_at(e,left,top,80,names[i],DIM);
        numeric_field(e,(Area){left+80,top,62,24},ids[i],read_field(e,ids[i]),ACCENT);
    }
    y+=((9/cols+1)-e->scroll[MATERIALS])*33;
    if(y>=a.y && y+26<a.y+a.h) {
        button(e,(Area){x,y,128,26},L"Save .s3mat",SAVE_MATERIAL,0,true);
        button(e,(Area){x+135,y,90,26},L"Reset",NEW_MATERIAL,0,false);
    }
}
void tools_panel(Editor *e,int panel,Area a) {
    if(panel==PROFILER) profiler(e,a);
    if(panel==LANDSCAPE) landscape_panel(e,a);
    if(panel==SCRIPT) script_panel(e,a);
    if(panel==MATERIALS) materials(e,a);
    if(panel==CONSOLE) {
        int y=a.y+a.h-35;
        button(e,(Area){a.x+10,y,a.w-20,27},L">   Type a command    /    help",COMMAND,0,false);
        for(unsigned j=e->scroll[CONSOLE];j<min(LOGS,e->logged) && y-23>=a.y;j++) {
            y-=23;
            text_at(e,a.x+16,y,a.w-30,e->log[(e->logged-1-j)%LOGS],j?DIM:TEXT);
        }
    }
}
