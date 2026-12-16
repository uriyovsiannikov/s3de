#include "../ui/ui.h"
#include "../viewport/view.h"
#include "../assets/assets.h"
#include <stdlib.h>

static void press(Editor *e,int x,int y,bool right) {
    e->sx=x; e->sy=y;
    e->pressed=target(e,x,y);
    Area v=e->viewport;
    if(e->page) { if(!right && e->pressed.action) e->drag=1; }
    else if(inside(v,x,y)) {
        if(e->game && e->running && e->play.generated && right) {
            e->drag=6;
            SetCapture(e->window);
            return;
        }
        if(e->previewing || e->game) return;
        x-=v.x; y-=v.y;
        e->sx=x; e->sy=y;
        if(!right && inside((Area){12,12,105,27},x,y)) { action(e,ORTHOGRAPHIC,0); return; }
        if(!right && inside((Area){123,12,93,27},x,y)) { if(!e->ortho) action(e,DEBUG_VIEW,0); return; }
        if(right) e->drag=2;
        else if(!e->running) {
            if(e->tool==SCULPT) {
                e->drag=4;
                terrain_brush(e,x,y,GetKeyState(VK_SHIFT)&0x8000);
            } else if((e->axis=pick_axis(e,x,y))>=0) {
                e->drag_amount=0;
                e->drag_origin=pivot(e,e->primary);
                e->drag=3;
            }
            else e->drag=5;
        }
    } else if(right) {
        if(e->pressed.action==SELECT_ROW) {
            action(e,SELECT_ROW,e->pressed.value);
            menu(e,1,x,y);
        } else menu(e,8,x,y);
    } else if(e->pressed.action) e->drag=1;
    if(e->drag) SetCapture(panel_owner(e,&x));
}
static void motion(Editor *e,int x,int y) {
    Hit h=e->pressed;
    Area v=e->viewport;
    if(e->drag==6) generated_look(&e->play,x-e->mx,y-e->my);
    else if(e->drag==2) {
        e->camera.yaw+=(x-e->mx)*.005f;
        e->camera.pitch=fminf(1.54f,fmaxf(-1.54f,e->camera.pitch-(y-e->my)*.005f));
    } else if(e->drag==3) drag_axis(e,x-v.x,y-v.y);
    else if(e->drag==4) terrain_brush(e,x-v.x,y-v.y,GetKeyState(VK_SHIFT)&0x8000);
    else if(e->drag==1 && h.action==SPLITTER) {
        if(!h.value) e->layout.left=x;
        if(h.value==1) e->layout.right=e->width-x;
        if(h.value==2) e->layout.bottom=e->height-y-27;
        resize_editor(e);
    } else if(e->drag==1 && (h.action==ASSET || h.action==SELECT_ROW || h.action==PANEL_TAB))
        SetCursor(LoadCursorW(NULL,IDC_SIZEALL));
}
static void release(Editor *e,int x,int y) {
    int drag=e->drag;
    e->drag=0; e->axis=-1;
    if(drag && GetCapture()) ReleaseCapture();
    if(drag==5) select_region(e,marquee(e,x,y),(GetKeyState(VK_CONTROL)&0x8000)!=0);
    if(drag==3 || drag==4) checkpoint(e);
    if(drag!=1) return;
    Hit h=e->pressed,t=target(e,x,y);
    bool moved=abs(x-e->sx)+abs(y-e->sy)>5;
    if(h.action==PANEL_TAB && moved) {
        if(x>=SPACE) {
            int slot=x/SPACE-1;
            if(slot<PANEL_COUNT && e->floating[slot]) dock_tab(e,h.value,slot+3);
            return;
        }
        if(!inside((Area){0,0,e->width,e->height},x,y)) {
            POINT at; GetCursorPos(&at);
            detach(e,h.value,(RECT){at.x-50,at.y-15,at.x+520,at.y+435});
            return;
        }
        for(int i=0;i<3;i++) if(inside(e->docks[i],x,y)) { dock_tab(e,h.value,i); return; }
        dock_tab(e,h.value,x<e->width/4?0:x>3*e->width/4?1:2);
    } else if(h.action==SELECT_ROW && moved && !e->running) {
        if(!e->selected[h.value]) select_item(e,h.value,false);
        if(t.action==SELECT_ROW) edit_objects(e,UNPARENT,t.value);
        else if(inside(e->docks[e->layout.docks[TREE]],x,y)) edit_objects(e,UNPARENT,NO_ID);
    } else if(h.action==ASSET && moved) {
        if(t.action==SELECT_ROW) select_item(e,t.value,false);
        else if(inside(e->viewport,x,y)) {
            unsigned i=pick_object(e,x-e->viewport.x,y-e->viewport.y);
            select_item(e,i,false);
        } else return;
        attach_asset(e,h.value);
    } else if(inside(h.rect,x,y)) action(e,h.action,h.value);
}
static void wheel(Editor *e,int x,int y,int step) {
    if(inside(e->viewport,x,y)) {
        if(e->ortho) { e->ortho=fminf(5000,fmaxf(.05f,e->ortho*powf(1.15f,step))); return; }
        Vec3 dir=rotate3(orientation(e->camera),(Vec3){0,0,1});
        e->camera.position=vadd(e->camera.position,vscale(dir,-step*.7f));
        return;
    }
    int start=x>=SPACE?x/SPACE+2:0;
    for(int k=start;k<(start?start+1:3) && k<3+PANEL_COUNT;k++) if(inside(e->docks[k],x%SPACE,y)) {
        int p=e->layout.active[k];
        if(p<0) return;
        int maxrow=p==PROJECT?max(0,(e->file_count-1)/max(1,(e->docks[k].w-12)/119)):
            p==SCRIPT?max(0,((int)e->node_count-1)/max(1,(e->docks[k].w-12)/151)):
            p==CONSOLE?max(0,(int)min(e->logged,LOGS)-1):p==MATERIALS?10/max(1,min(5,(e->docks[k].w-12)/151)):OBJECTS;
        e->scroll[p]=min(maxrow,max(0,e->scroll[p]+step*(p==TREE || p==INSPECTOR?2:1)));
    }
}
void mouse(Editor *e,HWND win,UINT msg,WPARAM key,LPARAM data) {
    POINT p={GET_X_LPARAM(data),GET_Y_LPARAM(data)};
    mouse_point(e,win,msg,&p);
    int x=p.x,y=p.y;
    if(msg==WM_MOUSEMOVE) motion(e,x,y);
    e->mx=x; e->my=y;
    if(msg==WM_LBUTTONDOWN || msg==WM_RBUTTONDOWN) {
        edit_finish(e,true);
        press(e,x,y,msg==WM_RBUTTONDOWN);
    }
    if(!e->page && msg==WM_MOUSEWHEEL) wheel(e,x,y,GET_WHEEL_DELTA_WPARAM(key)>0?-1:1);
    if(msg==WM_LBUTTONUP || msg==WM_RBUTTONUP) release(e,x,y);
    if(msg==WM_LBUTTONDBLCLK) {
        Hit h=target(e,x,y);
        if(h.action==PANEL_TAB) {
            if(e->layout.docks[h.value]>=3) dock_tab(e,h.value,min(2,h.value));
            else {
                POINT at; GetCursorPos(&at);
                detach(e,h.value,(RECT){at.x-55,at.y-25,at.x+515,at.y+425});
            }
        }
        if(h.action==ASSET) attach_asset(e,h.value);
        if(h.action==SELECT_ROW) focus_object(e);
    }
    hover_update(e);
    InvalidateRect(e->window,NULL,FALSE);
}
