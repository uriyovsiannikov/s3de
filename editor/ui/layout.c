#include "ui.h"

void reset_layout(Editor *e) {
    close_windows(e);
    e->layout=(Layout){.left=230,.right=304,.bottom=215,.grid=false,
        .docks={0,1,2,2,2,2,2,2},.active={TREE,INSPECTOR,PROJECT,-1,-1,-1,-1,-1,-1,-1,-1}};
}
static bool path(Editor *e,wchar_t *out) { return file_join(out,e->exe,L"workspace.s3layout"); }
void layout_save(Editor *e) {
    wchar_t file[260];
    for(int i=0;i<PANEL_COUNT;i++) if(e->floating[i] && !IsIconic(e->floating[i]))
        GetWindowRect(e->floating[i],e->layout.floating+i);
    if(path(e,file)) save_write(file,2,&e->layout,sizeof(Layout));
}
void layout_load(Editor *e) {
    reset_layout(e);
    wchar_t file[260];
    Layout l;
    if(!path(e,file) || !save_read(file,2,&l,sizeof(l))) return;
    for(int i=0;i<PANEL_COUNT;i++) if((unsigned)l.docks[i]>=3+PANEL_COUNT || l.active[l.docks[i]]<0) return;
    for(int i=0;i<3+PANEL_COUNT;i++) {
        if(l.active[i]==-1) continue;
        if((unsigned)l.active[i]>=PANEL_COUNT || l.docks[l.active[i]]!=i) return;
    }
    e->layout=l;
}
void resize_editor(Editor *e) {
    RECT rc;
    GetClientRect(e->window,&rc);
    int w=e->width=MulDiv(rc.right,96,e->dpi),h=e->height=MulDiv(rc.bottom,96,e->dpi);
    Layout *l=&e->layout;
    int a=l->active[0]<0?0:max(166,min(w/3,l->left));
    int b=l->active[1]<0?0:max(245,min(w/3,l->right));
    int c=l->active[2]<0?0:max(128,min(h/2,l->bottom));
    e->docks[0]=(Area){0,80,a,h-107-c};
    e->docks[1]=(Area){w-b,80,b,h-107};
    e->docks[2]=(Area){0,h-23-c,w-b-4,c};
    Area v={a+4,114,max(1,w-b-a-8),max(1,h-c-141)};
    e->viewport=v;
    if(e->view) MoveWindow(e->view,MulDiv(v.x,e->dpi,96),MulDiv(v.y,e->dpi,96),
        MulDiv(v.w,e->dpi,96),MulDiv(v.h,e->dpi,96),TRUE);
    InvalidateRect(e->window,NULL,FALSE);
}
void set_tab(Editor *e,int panel) {
    e->layout.active[e->layout.docks[panel]]=panel;
}
void dock_tab(Editor *e,int id,int dest) {
    Layout *l=&e->layout;
    int old=l->docks[id];
    if(old!=dest) {
        l->docks[id]=dest;
        if(l->active[old]==id) {
            l->active[old]=-1;
            for(int i=0;i<PANEL_COUNT;i++) if(l->docks[i]==old) { l->active[old]=i; break; }
        }
        if(old>=3 && l->active[old]<0) reattach(e,old-3);
    }
    set_tab(e,id);
    resize_editor(e);
}
void tabs(Editor *e,int index) {
    static const wchar_t *names[]={L"Hierarchy",L"Inspector",L"Assets",L"Console",L"Profiler",
                                    L"Material",L"Terrain",L"Script"};
    Area d=e->docks[index];
    int active=e->layout.active[index],n=0;
    if(active<0 || !d.w || !d.h) return;
    if(index>=3) {
        wchar_t title[32]={0};
        HWND win=e->floating[index-3];
        GetWindowTextW(win,title,32);
        if(wcscmp(title,names[active])) SetWindowTextW(win,names[active]);
    }
    fill(e,d,PANEL);
    fill(e,(Area){d.x,d.y,d.w,33},RAISED);
    for(int i=0;i<PANEL_COUNT;i++) if(e->layout.docks[i]==index) n++;
    int width=min(99,d.w/max(n,1)),x=d.x;
    for(int i=0;i<PANEL_COUNT;i++) if(e->layout.docks[i]==index) {
        Area tab={x,d.y,width,33};
        if(active==i) {
            fill(e,tab,PANEL);
            fill(e,(Area){x,d.y,width,2},ACCENT);
        } else if(inside(tab,e->mx,e->my)) fill(e,tab,HOVER);
        label(e,tab,names[i],active==i?TEXT:DIM,e->bold,DT_CENTER);
        hit(e,tab,PANEL_TAB,i);
        x+=width;
    }
    d.y+=34; d.h-=34;
    clip_begin(e,d);
    if(active==TREE) tree_panel(e,d);
    else if(active==INSPECTOR) inspector(e,d);
    else if(active==PROJECT) asset_panel(e,d);
    else tools_panel(e,active,d);
    clip_end(e);
}
