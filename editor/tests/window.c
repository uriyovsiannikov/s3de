#include "../ui/ui.h"

static void send_mouse(Editor *e,UINT msg,int x,int y) {
    SendMessageW(e->window,msg,0,MAKELPARAM(x,y));
}
static bool click(Editor *e,int cmd,int value,int dx,int dy) {
    if(!paint(e)) return false;
    for(int i=0;i<e->hit_count;i++) {
        Hit h=e->hits[i];
        if(h.action!=cmd || h.value!=value) continue;
        int x=h.rect.x+h.rect.w/2,y=h.rect.y+h.rect.h/2;
        send_mouse(e,WM_LBUTTONDOWN,x,y);
        send_mouse(e,WM_MOUSEMOVE,x+dx,y+dy);
        send_mouse(e,WM_LBUTTONUP,x+dx,y+dy);
        return true;
    }
    return false;
}
bool window_test(Editor *e) {
    reset_layout(e);
    resize_editor(e);
    action(e,HOME_PAGE,0);
    if(!click(e,PREFERENCES,0,0,0) || e->page!=PREFERENCES ||
       !click(e,THEME,2,0,0) || e->prefs.theme!=2 ||
       !click(e,RESUME,0,0,0) || e->page) return false;
    int width=e->viewport.w;
    if(!detach(e,INSPECTOR,(RECT){90,90,610,780}) || !paint(e) || e->viewport.w<=width) return false;
    bool found=false;
    for(int i=0;i<e->hit_count;i++) if(e->hits[i].action==FIELD && e->hits[i].rect.x>=SPACE) {
        edit_begin(e,e->hits[i]);
        if(!e->input || GetParent(e->input)!=e->floating[INSPECTOR]) return false;
        edit_finish(e,false);
        found=true;
        break;
    }
    dock_tab(e,CONSOLE,INSPECTOR+3);
    if(!paint(e) || e->layout.active[3+INSPECTOR]!=CONSOLE) return false;
    Layout saved=e->layout;
    reset_layout(e);
    e->layout=saved;
    restore_windows(e);
    if(!e->floating[INSPECTOR] || !paint(e)) return false;
    SendMessageW(e->floating[INSPECTOR],WM_CLOSE,0,0);
    if(!found || e->layout.docks[CONSOLE]!=2 || e->floating[INSPECTOR] || e->viewport.w!=width || e->quit) return false;
    int h=e->viewport.h;
    if(!draw_view(e,0) || !click(e,SPLITTER,2,0,-35) || e->viewport.h>=h || !draw_view(e,0)) return false;
    if(!click(e,PANEL_TAB,CONSOLE,-90,-110) || e->layout.active[0]!=CONSOLE) return false;
    if(!click(e,PANEL_TAB,TREE,0,0) || !click(e,SELECT_ROW,2,0,0) || e->primary!=2) return false;
    float yaw=e->camera.yaw;
    SendMessageW(e->view,WM_RBUTTONDOWN,0,MAKELPARAM(100,100));
    SendMessageW(e->view,WM_MOUSEMOVE,0,MAKELPARAM(134,117));
    SendMessageW(e->view,WM_RBUTTONUP,0,MAKELPARAM(134,117));
    if(yaw==e->camera.yaw || e->drag) return false;
    if(build_settings(e)!=IDCANCEL) return false;
    SendMessageW(e->window,WM_KEYDOWN,VK_F5,0);
    return e->running && click(e,PAUSE,0,0,0) && e->paused && draw_view(e,.03f)
        && click(e,STOP,0,0,0) && !e->running && draw_view(e,0);
}
