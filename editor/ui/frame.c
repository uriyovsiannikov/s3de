#include "ui.h"
static void top(Editor *e) {
    const wchar_t *menus[]={L"File",L"Edit",L"View",L"Scene",L"Build",L"Tools",L"Help"};
    fill(e,(Area){0,0,e->width,35},0x15181e);
    icon(e,LOGO_ICON,22,17,0x93d4ff);
    wordmark(e,42,10);
    int x=114;
    for(int i=0;i<7;i++) {
        int width=i==3?62:51;
        Area item={x,2,width,31};
        if(inside(item,e->mx,e->my)) round_box(e,item,HOVER,4);
        label(e,item,menus[i],TEXT,e->font,DT_CENTER);
        hit(e,item,MAIN_MENU,i);
        x+=width;
    }
    wchar_t name[280];
    wchar_t *base=wcsrchr(e->file,L'\\');
    swprintf(name,280,L"%ls%ls",base?base+1:e->doc->items[0].mask && !wcscmp(e->doc->items[0].name,L"Island")?L"Beacon Island":L"Untitled",e->dirty?L"  *":L"");
    label(e,(Area){x,0,e->width-x-24,34},name,DIM,e->bold,DT_RIGHT);
}
void toolbar(Editor *e) {
    top(e);
    int w=e->width;
    fill(e,(Area){0,36,w,40},PANEL);
    button(e,(Area){10,42,38,28},L"↶",UNDO,0,false);
    button(e,(Area){52,42,38,28},L"↷",REDO,0,false);
    const wchar_t *names[]={L"Move",L"Rotate",L"Scale"};
    for(int i=0;i<3;i++) button(e,(Area){107+68*i,42,64,28},names[i],MOVE_TOOL+i,0,e->tool==MOVE_TOOL+i);
    button(e,(Area){324,42,64,28},e->layout.local?L"Local":L"Global",LOCAL_SPACE,0,e->layout.local);
    int center=max(470,w/2);
    for(int i=0;i<4;i++) {
        Area a={center-76+i*39,42,36,28};
        round_box(e,a,hover_color(e,a,(i==1 && e->paused)?ACTIVE:RAISED),4);
        icon(e,PLAY_ICON+i,a.x+17,56,!i?GREEN:i==2 && e->running?RED:e->running?TEXT:MUTED);
        hit(e,a,PLAY+i,0);
    }
    button(e,(Area){w-230,42,59,28},L"Snap",SNAP,0,e->layout.snap);
    button(e,(Area){w-167,42,57,28},L"Grid",GRID,0,e->layout.grid);
    button(e,(Area){w-99,42,89,28},L"Build game",EXPORT_GAME,0,true);
}
bool paint(Editor *e) {
    RECT rc;
    GetClientRect(e->window,&rc);
    if(!canvas_begin(e,e->main_canvas,rc.right,rc.bottom)) return false;
    e->hit_count=0;
    fill(e,(Area){0,0,e->width+1,e->height+1},BASE);
    if(e->page) { home_draw(e); return canvas_end(e); }
    toolbar(e);
    for(int i=0;i<3;i++) tabs(e,i);
    Area v=e->viewport;
    fill(e,(Area){v.x,80,v.w,34},PANEL);
    button(e,(Area){v.x+4,83,70,27},L"Scene",SCENE_TAB,0,!e->game);
    button(e,(Area){v.x+78,83,70,27},L"Game",GAME_TAB,0,e->game);
    if(v.w>320) button(e,(Area){v.x+v.w-125,83,120,27},L"Set game view",USE_CAMERA,0,false);
    hit(e,(Area){v.x-4,80,5,v.h+34},SPLITTER,0);
    hit(e,(Area){v.x+v.w,80,5,e->height-106},SPLITTER,1);
    hit(e,(Area){0,v.y+v.h,v.x+v.w,5},SPLITTER,2);
    int y=e->height-23;
    fill(e,(Area){0,y,e->width,24},0x182b40);
    round_box(e,(Area){12,y+8,7,7},e->running?GREEN:ACCENT,4);
    text_at(e,27,y,e->width-470,e->status,TEXT);
    wchar_t info[128];
    Timeline t=renderer_timeline(e->scene.gpu);
    double cpu=0,gpu=0;
    for(int i=0;i<PASS_COUNT;i++) { cpu+=t.cpu[i]; gpu+=t.gpu[i]; }
    if(!e->fps) wcscpy(info,L"DirectX 11    /    Forward+");
    else swprintf(info,128,L"%ls   /   %.0f FPS    CPU %.2f ms    GPU %.2f ms    %u draws    DX11",
        e->paused?L"Paused":e->running?L"Play":L"Edit",e->fps,cpu,gpu,renderer_stats(e->scene.gpu).draws);
    label(e,(Area){e->width-435,y,419,23},info,TEXT,e->small,DT_RIGHT);
    hint(e,e->width,e->height);
    bool ok=canvas_end(e);
    paint_windows(e);
    return ok;
}
