#define WIN32_LEAN_AND_MEAN
#include "diagnostics.h"
#include <wchar.h>

void diagnostic_key(Diagnostics *d,Renderer *r,WPARAM key) {
    if(key==VK_F1) {
        d->view=(d->view+1)%VIEW_COUNT;
        debug_view(r,d->view);
    }
    if(key==VK_F2) d->bounds=!d->bounds;
    if(key==VK_F3) d->tree=!d->tree;
    if(key==VK_F4) d->timing=!d->timing;
    if(key>=VK_F2 && key<=VK_F4)
        debug_reserve(r,(d->bounds || d->tree)?16384:256);
}
static void bar(Renderer *r,const double times[PASS_COUNT],int y) {
    const Vec3 colors[]={{1,.6f,.2f},{.3f,.6f,1},{.2f,1,.6f},{1,.3f,.55f},{.8f,.55f,1}};
    float x=16;
    for(unsigned i=0;i<PASS_COUNT;i++) {
        float end=x+(float)times[i]*40;
        for(int j=0;j<8;j++)
            debug_screen_line(r,(Vec3){x,y+j+.5f,0},(Vec3){end,y+j+.5f,0},colors[i]);
        x=end;
    }
    for(unsigned tick=0;tick<=16;tick++) {
        float pos=16.5f+tick*40;
        debug_screen_line(r,(Vec3){pos,y+9,0},(Vec3){pos,y+12,0},(Vec3){1,1,1});
    }
}
void diagnostic_draw(Diagnostics *d,Renderer *r,Physics *p,HWND win) {
    if(d->bounds || d->tree) debug_physics(r,p,d->bounds,d->tree);
    if(!d->timing) return;
    Timeline t=renderer_timeline(r);
    bar(r,t.cpu,16);
    bar(r,t.gpu,32);
    static ULONGLONG next;
    if(GetTickCount64()<next) return;
    next=GetTickCount64()+300;
    double cpu=0,gpu=0;
    for(unsigned i=0;i<PASS_COUNT;i++) { cpu+=t.cpu[i]; gpu+=t.gpu[i]; }
    ArenaStats a=arena_stats();
    AssetMemory m=renderer_memory(r);
    wchar_t text[256];
    swprintf(text,256,L"S3DE | CPU %.3f ms | GPU %.3f ms | Arenas %.2f MiB (peak %.2f)"
        L" | Mesh + atlas %.2f MiB | %u meshes | %u layers | Frame %llu",
        cpu,gpu,a.bytes/1048576.,a.peak/1048576.,(m.mesh_bytes+m.atlas_bytes)/1048576.,
        m.meshes,m.layers,(unsigned long long)t.frame);
    SetWindowTextW(win,text);
}
