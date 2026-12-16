#include "window.h"
#include "../ui/ui.h"
#include "../project/project.h"
#include <shellapi.h>

static void redraw(Editor *e) {
    PAINTSTRUCT paint_info;
    BeginPaint(e->window,&paint_info);
    if(e->main_canvas && !IsIconic(e->window)) paint(e);
    EndPaint(e->window,&paint_info);
}
static LRESULT CALLBACK proc(HWND win,UINT msg,WPARAM key,LPARAM data) {
    Editor *e=(Editor *)GetWindowLongPtrW(win,GWLP_USERDATA);
    if(msg==WM_NCCREATE) {
        e=((CREATESTRUCTW*)data)->lpCreateParams;
        SetWindowLongPtrW(win,GWLP_USERDATA,(LONG_PTR)e);
    }
    if(!e || !e->window) return DefWindowProcW(win,msg,key,data);
    if(msg==WM_TIMER && key==71) {
        ULONGLONG age=GetTickCount64()-e->hover_start;
        if(age>=540) KillTimer(win,71);
        if(age<190 || age>=540) InvalidateRect(win,NULL,FALSE);
        return 0;
    }
    if(msg==WM_ERASEBKGND) return 1;
    if(win!=e->window && win!=e->view) for(int i=0;i<PANEL_COUNT;i++) if(e->floating[i]==win) {
        if(msg==WM_CLOSE) {
            for(int j=0;j<PANEL_COUNT;j++) if(e->layout.docks[j]==i+3) dock_tab(e,j,min(2,j));
            return 0;
        }
        if(msg==WM_PAINT) { ValidateRect(win,NULL); InvalidateRect(e->window,NULL,FALSE); return 0; }
        if(msg==WM_SIZE) { InvalidateRect(e->window,NULL,FALSE); return 0; }
        if(msg==WM_GETMINMAXINFO) {
            ((MINMAXINFO*)data)->ptMinTrackSize=(POINT){340,235};
            return 0;
        }
        if(msg==WM_DPICHANGED) {
            RECT *r=(RECT*)data;
            SetWindowPos(win,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
            return 0;
        }
    }
    if(msg==WM_CLOSE) { if(confirm_discard(e)) e->quit=true; return 0; }
    if(msg==WM_GETMINMAXINFO && win==e->window) {
        ((MINMAXINFO*)data)->ptMinTrackSize=(POINT){MulDiv(995,e->dpi,96),MulDiv(700,e->dpi,96)};
        return 0;
    }
    if(msg==WM_PAINT && win==e->window) { redraw(e); return 0; }
    if(msg==WM_SIZE && win==e->window && !IsIconic(win)) { resize_editor(e); return 0; }
    if(msg==WM_DPICHANGED && win==e->window) {
        RECT *area=(RECT*)data;
        e->dpi=HIWORD(key);
        SetWindowPos(win,NULL,area->left,area->top,area->right-area->left,area->bottom-area->top,
                     SWP_NOZORDER|SWP_NOACTIVATE);
        resize_editor(e);
        return 0;
    }
    if(!e->doc) return DefWindowProcW(win,msg,key,data);
    if(msg==WM_DROPFILES) {
        HDROP drop=(HDROP)key;
        for(unsigned i=0;i<DragQueryFileW(drop,UINT32_MAX,NULL,0);i++) {
            wchar_t path[260];
            if(DragQueryFileW(drop,i,NULL,0)<260 && DragQueryFileW(drop,i,path,260)) import_file(e,path);
        }
        DragFinish(drop);
        if(e->page && *e->file) home(e,RESUME,0);
        InvalidateRect(e->window,NULL,FALSE);
        return 0;
    }
    if(msg==WM_KEYDOWN && !(data&(1L<<30))) { shortcut(e,key); return 0; }
    if(msg==WM_CAPTURECHANGED && e->drag) {
        if(e->drag>=3) checkpoint(e);
        e->drag=0;
        e->axis=-1;
    }
    if(msg>=WM_MOUSEFIRST && msg<=WM_MOUSEWHEEL) { mouse(e,win,msg,key,data); return 0; }
    return DefWindowProcW(win,msg,key,data);
}
bool open_window(Editor *e,HINSTANCE app) {
    WNDCLASSW wc={.hInstance=app,.lpfnWndProc=proc,.lpszClassName=L"S3DE.Editor",
                  .style=CS_DBLCLKS,.hCursor=LoadCursorW(NULL,IDC_ARROW)};
    if(!RegisterClassW(&wc)) return false;
    e->window=CreateWindowW(wc.lpszClassName,L"S3DE Editor",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,1440,940,NULL,NULL,app,e);
    if(!e->window) return false;
    e->dpi=e->smoke?96:GetDpiForWindow(e->window);
    layout_load(e);
    e->view=CreateWindowW(wc.lpszClassName,L"Scene",WS_CHILD|WS_VISIBLE,0,0,1,1,e->window,NULL,app,e);
    DragAcceptFiles(e->window,TRUE);
    DragAcceptFiles(e->view,TRUE);
    fonts(e,true);
    resize_editor(e);
    return e->view!=NULL;
}
bool message_loop(Editor *e) {
    MSG msg;
    while(PeekMessageW(&msg,NULL,0,0,PM_REMOVE)) {
        if(msg.message==WM_QUIT) return false;
        if(e->input && msg.message==WM_KEYDOWN && (msg.wParam==VK_RETURN || msg.wParam==VK_ESCAPE)) {
            edit_finish(e,msg.wParam==VK_RETURN); continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return !e->quit;
}
