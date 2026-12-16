#pragma once
#include "runtime/generated.h"
#include "snapshot.h"

static bool launch_scene(Stage *stage,const char *args,wchar_t *file,unsigned *index) {
    if(*index==UINT32_MAX)
        *index=strstr(args,"--harbor")?2:strstr(args,"--meridian")?3:strstr(args,"--island")?0:1;
    wchar_t root[260];
    if(!file_join(root,stage->root,L"Samples") || !file_join(file,root,L"Examples.s3project")) return false;
    wcscpy(stage->root,root);
    return true;
}
static void launcher_key(HWND win,Simulation *sim,unsigned key,bool *paused) {
    Generated *g=sim->stage->generated;
    if(key=='P') *paused=!*paused;
    if(!g || g->kind!=MERIDIAN) return;
    if(key==VK_SPACE && !g->player.walking) *paused=!*paused;
    if(key!=VK_F5 && key!=VK_F9) return;
    World *w=sim->stage->world;
    if(!snapshot(w,&g->camera,key==VK_F5) || (key==VK_F9 && !physics_sync(sim->physics))) {
        MessageBoxW(win,L"Cannot save or load quick.s3scene",L"S3DE",MB_ICONWARNING);
    } else if(key==VK_F9) {
        g->player=(Player){0};
        sim->accumulator=0;
        *paused=true;
        g->time=w->box[g->lamps[0]].yaw/.7f;
    }
}
