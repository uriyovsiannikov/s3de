#include "ui.h"

void hover_update(Editor *e) {
    Hit now=target(e,e->mx,e->my);
    if(now.action==e->hover.action && now.value==e->hover.value &&
       now.rect.x==e->hover.rect.x && now.rect.y==e->hover.rect.y) return;
    e->hover=now;
    e->hover_start=GetTickCount64();
    if(now.action) SetTimer(e->window,71,16,NULL);
}
unsigned hover_color(Editor *e,Area a,unsigned base) {
    if(!inside(a,e->mx,e->my)) return base;
    float t=fminf(1,(GetTickCount64()-e->hover_start)/145.f);
    t=t*t*(3-2*t);
    unsigned start=palette(e,base),end=palette(e,e->drag==1?ACTIVE:HOVER),out=0;
    for(int shift=0;shift<=16;shift+=8) {
        float a=(start>>shift)&255,b=(end>>shift)&255;
        out|=(unsigned)(a+t*(b-a))<<shift;
    }
    return out;
}
static const wchar_t *help(int cmd) {
    switch(cmd) {
    case MOVE_TOOL: return L"Move along an axis or drag the center freely";
    case ROTATE_TOOL: return L"Drag a colored ring to rotate";
    case SCALE_TOOL: return L"Drag the center for uniform scale";
    case PLAY: return L"Play a separate copy of the scene";
    case PAUSE: return L"Pause or resume simulation";
    case STEP: return L"Advance one frame";
    case STOP: return L"Stop and restore the scene";
    case GRID: return L"Toggle adaptive grid";
    case SNAP: return L"Snap to 0.5 m, 15° or 0.1 scale";
    case LOCAL_SPACE: return L"Switch local and global axes";
    case FIELD: return L"Enter a value and press Enter";
    case PANEL_TAB: return L"Drag to dock or double-click to detach";
    case SELECT_ROW: return L"Ctrl-click to extend selection or drag to parent";
    case EXPORT_GAME: return L"Export a standalone game folder";
    case USE_CAMERA: return L"Use this camera for Game and export";
    case UNDO: return L"Undo scene edit";
    case REDO: return L"Redo scene edit";
    case ASSET: return L"Double-click to use or drag onto an object";
    default: return NULL;
    }
}
void hint(Editor *e,int w,int h) {
    Hit item=e->hover;
    if(e->input || e->drag || item.rect.x/SPACE!=e->hit_offset/SPACE ||
        GetTickCount64()-e->hover_start<540 || !inside(item.rect,e->mx+e->hit_offset,e->my)) return;
    const wchar_t *text=help(item.action);
    if(!text) return;
    unsigned chord=shortcut_for(e,item.action);
    wchar_t key[64]={0},line[160];
    if(chord) key_name(chord,key);
    swprintf(line,160,L"%ls   %ls",text,key);
    int width=min(w-12,22+(int)wcslen(line)*7);
    int x=max(6,min(w-width-6,e->mx-14)),y=min(h-34,item.rect.y+item.rect.h+4);
    if(y<item.rect.y+item.rect.h) y=item.rect.y-32;
    if(!e->hit_offset && inside(e->viewport,x,y+20)) y=item.rect.y-32;
    round_box(e,(Area){x,y,width,29},LINE,6);
    round_box(e,(Area){x+1,y+1,width-2,27},BASE,5);
    label(e,(Area){x+9,y,width-16,29},line,TEXT,e->small,0);
}
