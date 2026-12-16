#include "view.h"
#include "../ui/ui.h"

void viewport_overlay(UI *ui,void *context,float w,float h) {
    Editor *e=context;
    if(e->previewing) {
        ui_fill(ui,(Rect){12,12,250,27},0xd3171d27);
        ui_text(ui,(Rect){22,12,230,27},e->files[e->asset].name,0xffedf2fa,false);
        return;
    }
    if(e->game) return;
    handles(e,ui);
    if(e->drag==5) {
        Area a=marquee(e,e->mx,e->my);
        ui_fill(ui,(Rect){a.x,a.y,a.w,a.h},0x383e9fff);
        unsigned c=0xff75bfff;
        ui_fill(ui,(Rect){a.x,a.y,a.w,1},c);
        ui_fill(ui,(Rect){a.x,a.y+a.h,a.w,1},c);
        ui_fill(ui,(Rect){a.x,a.y,1,a.h},c);
        ui_fill(ui,(Rect){a.x+a.w,a.y,1,a.h},c);
    }
    ui_fill(ui,(Rect){12,12,105,27},0xd3171d27);
    ui_text(ui,(Rect){23,12,90,27},e->ortho?L"Orthographic":L"Perspective",0xffedf2fa,false);
    static const wchar_t *modes[VIEW_COUNT]={L"Lit",L"Normals",L"Depth",L"Lights",L"Shadows",
        L"AO",L"Bloom",L"Hi-Z",L"Contact"};
    ui_fill(ui,(Rect){123,12,93,27},0xd3171d27);
    ui_text(ui,(Rect){135,12,76,27},e->ortho?L"Solid":modes[e->debug],0xffedf2fa,false);
    Mat4 m=view_matrix(e->camera);
    unsigned colors[]={0xffff7e79,0xff73e0a1,0xff6faeff};
    for(int i=0;i<3;i++) {
        float x=w-52+28*m.m[i][0],y=54-28*m.m[i][1];
        ui_line(ui,w-52,54,x,y,colors[i],2);
        ui_circle(ui,x,y,4,colors[i],3);
    }
    if(h>160) {
        wchar_t key[64],line[128];
        key_name(shortcut_for(e,FOCUS),key);
        swprintf(line,128,L"RMB + WASD   •   %ls  Focus   •   Q / E",key);
        ui_fill(ui,(Rect){12,h-37,282,25},0xc9161c26);
        ui_text(ui,(Rect){21,h-37,268,25},line,0xffd0dbe8,false);
    }
}
void move_camera(Editor *e,float dt) {
    if(e->game || e->drag!=2 || GetForegroundWindow()!=e->window) return;
#define HELD(k) ((GetAsyncKeyState(k)&0x8000)!=0)
    Vec3 delta={HELD('D')-HELD('A'),0,HELD('W')-HELD('S')};
    delta=rotate3(orientation(e->camera),delta);
    delta.y+=HELD('E')-HELD('Q');
    e->camera.position=vadd(e->camera.position,vscale(unit3(delta),dt*(HELD(VK_SHIFT)?22:6)));
#undef HELD
}
bool draw_view(Editor *e,float dt) {
    Renderer *gpu=e->scene.gpu;
    Area a=e->viewport;
    if(!renderer_resize(gpu,MulDiv(a.w,e->dpi,96),MulDiv(a.h,e->dpi,96))) return false;
    if(e->previewing && !e->running) {
        e->preview_angle+=dt*.64f;
        e->preview->local[0].rotation=axis_angle((Vec3){0,1,0},e->preview_angle);
        ui_overlay(gpu,viewport_overlay,e,e->dpi);
        Environment sky=environment(e->doc,0);
        return renderer_environment(gpu,&sky) && render_camera(gpu,e->preview,e->jobs,(Camera){{0,2.1f,-3},0,-.23f});
    }
    move_camera(e,dt);
    if(!e->game) {
        if(e->colliders || e->bvh) debug_physics(gpu,e->running?e->sim.physics:e->physics,e->colliders,e->bvh);
        if(e->nav) nav_overlay(e);
    }
    ui_overlay(gpu,viewport_overlay,e,e->dpi);
    float elapsed=e->pending_step+(e->running && !e->paused?dt:0);
    e->pending_step=0;
    if(e->running) {
        if(game_frame(&e->sim,e->camera,elapsed,e->game && GetForegroundWindow()==e->window,e->game)) return true;
        play_end(e);
        notice(e,L"Play stopped. Check scene, physics and scripts.");
    }
    return scene_render(&e->scene,e->doc,NULL,e->game?e->doc->camera:e->camera,0,false,e->game);
}
