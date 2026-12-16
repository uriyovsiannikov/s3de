#include "ui.h"
#include <shellapi.h>

static int default_dock(int id) { return id==TREE?0:id==INSPECTOR?1:2; }

void reattach(Editor *e,int id) {
    HWND win=e->floating[id];
    if(!win) return;
    if(e->input && GetParent(e->input)==win) edit_finish(e,true);
    canvas_free(e->surfaces[id]);
    e->surfaces[id]=NULL;
    e->floating[id]=NULL;
    e->docks[id+3]=(Area){0};
    DestroyWindow(win);
}
void close_windows(Editor *e) {
    for(int i=0;i<PANEL_COUNT;i++) reattach(e,i);
}
static bool spawn_panel(Editor *e,int slot,int id,RECT r) {
    static const wchar_t *names[]={L"Hierarchy",L"Inspector",L"Assets",L"Console",
        L"Profiler",L"Material",L"Terrain",L"Script"};
    if(!MonitorFromRect(&r,MONITOR_DEFAULTTONULL)) {
        RECT main;
        GetWindowRect(e->window,&main);
        r=(RECT){main.left+90,main.top+90,main.left+610,main.top+510};
    }
    HWND w=CreateWindowExW(WS_EX_TOOLWINDOW,L"S3DE.Editor",names[id],
        WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,r.left,r.top,max(320,r.right-r.left),
        max(230,r.bottom-r.top),e->window,NULL,GetModuleHandleW(NULL),e);
    if(!w) return false;
    e->surfaces[slot]=canvas_create(e,w);
    if(!e->surfaces[slot]) { DestroyWindow(w); return false; }
    e->floating[slot]=w;
    DragAcceptFiles(w,TRUE);
    if(!e->smoke) ShowWindow(w,SW_SHOWNOACTIVATE);
    return true;
}
bool detach(Editor *e,int id,RECT r) {
    int slot=id;
    if(e->floating[slot]) for(slot=0;slot<PANEL_COUNT && e->floating[slot];slot++) {}
    if(slot>=PANEL_COUNT || !spawn_panel(e,slot,id,r)) return false;
    dock_tab(e,id,slot+3);
    return true;
}
void restore_windows(Editor *e) {
    for(int i=0;i<PANEL_COUNT;i++) {
        int active=e->layout.active[i+3];
        if(active<0 || spawn_panel(e,i,active,e->layout.floating[i])) continue;
        for(int j=0;j<PANEL_COUNT;j++) if(e->layout.docks[j]==i+3) dock_tab(e,j,default_dock(j));
    }
}
void paint_windows(Editor *e) {
    int dpi=e->dpi,mouse=e->mx;
    for(int i=0;i<PANEL_COUNT;i++) {
        HWND w=e->floating[i];
        if(!w || IsIconic(w)) continue;
        RECT rc;
        GetClientRect(w,&rc);
        e->dpi=GetDpiForWindow(w);
        if(!canvas_begin(e,e->surfaces[i],rc.right,rc.bottom)) continue;
        e->hit_offset=SPACE*(i+1);
        e->mx=mouse-e->hit_offset;
        e->docks[i+3]=(Area){0,0,MulDiv(rc.right,96,e->dpi),MulDiv(rc.bottom,96,e->dpi)};
        tabs(e,i+3);
        hint(e,e->docks[i+3].w,e->docks[i+3].h);
        canvas_end(e);
    }
    e->hit_offset=0;
    e->dpi=dpi; e->mx=mouse;
}
HWND panel_owner(Editor *e,int *x) {
    int i=*x/SPACE-1;
    if(i<0 || i>=PANEL_COUNT || !e->floating[i]) return e->window;
    *x-=SPACE*(i+1);
    return e->floating[i];
}
void mouse_point(Editor *e,HWND win,UINT msg,POINT *pt) {
    if(msg!=WM_MOUSEWHEEL) ClientToScreen(win,pt);
    HWND under=e->drag==1 || msg==WM_MOUSEWHEEL?WindowFromPoint(*pt):win;
    for(int i=0;i<PANEL_COUNT;i++) if(e->floating[i] && under==e->floating[i]) {
        ScreenToClient(under,pt);
        int dpi=GetDpiForWindow(under);
        pt->x=SPACE*(i+1)+MulDiv(pt->x,96,dpi);
        pt->y=MulDiv(pt->y,96,dpi);
        return;
    }
    ScreenToClient(e->window,pt);
    pt->x=MulDiv(pt->x,96,e->dpi);
    pt->y=MulDiv(pt->y,96,e->dpi);
}
