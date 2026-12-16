#include "dialog.h"

static HWND control(HWND w,int id,const wchar_t *type,const wchar_t *text,DWORD style,int x,int y,int width,int h) {
    int dpi=GetDpiForWindow(w);
    HWND child=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|style|(id?WS_TABSTOP:0),
        MulDiv(x,dpi,96),MulDiv(y,dpi,96),MulDiv(width,dpi,96),MulDiv(h,dpi,96),
        w,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
    Editor *e=(Editor *)GetWindowLongPtrW(w,DWLP_USER);
    SendMessageW(child,WM_SETFONT,(WPARAM)e->font,TRUE);
    return child;
}
static void label(HWND w,const wchar_t *text,int x,int y,int width) {
    control(w,0,L"STATIC",text,SS_LEFT,x,y,width,22);
}
static void edit(HWND w,int id,const wchar_t *caption,const wchar_t *text,int y,int limit) {
    label(w,caption,20,y+3,108);
    HWND c=control(w,id,L"EDIT",text,WS_BORDER|ES_AUTOHSCROLL,128,y,id==ICON_FIELD?303:352,24);
    SendMessageW(c,EM_SETLIMITTEXT,limit,0);
}
void build_switches(HWND w,int change) {
    if(change==PROFILE_FIELD) {
        bool debug=ComboBox_GetCurSel(GetDlgItem(w,PROFILE_FIELD))==1;
        CheckDlgButton(w,PACK_FIELD,!debug);
        CheckDlgButton(w,SCRIPTS_FIELD,!debug);
        CheckDlgButton(w,SHADERS_FIELD,!debug);
        CheckDlgButton(w,SYMBOLS_FIELD,debug);
        CheckDlgButton(w,RELOAD_FIELD,debug);
    }
    bool pack=IsDlgButtonChecked(w,PACK_FIELD)==BST_CHECKED;
    if(pack) {
        CheckDlgButton(w,SCRIPTS_FIELD,BST_CHECKED);
        CheckDlgButton(w,SHADERS_FIELD,BST_CHECKED);
    }
    EnableWindow(GetDlgItem(w,SCRIPTS_FIELD),!pack);
    EnableWindow(GetDlgItem(w,SHADERS_FIELD),!pack);
    bool loose=IsDlgButtonChecked(w,SCRIPTS_FIELD)!=BST_CHECKED;
    if(!loose) CheckDlgButton(w,RELOAD_FIELD,BST_UNCHECKED);
    EnableWindow(GetDlgItem(w,RELOAD_FIELD),loose);
}
bool build_controls(HWND w,Editor *e,const Profile *p) {
    int dpi=GetDpiForWindow(w);
    RECT r={0,0,MulDiv(500,dpi,96),MulDiv(564,dpi,96)},owner;
    AdjustWindowRectExForDpi(&r,GetWindowLongW(w,GWL_STYLE),FALSE,GetWindowLongW(w,GWL_EXSTYLE),dpi);
    GetWindowRect(e->window,&owner);
    int width=r.right-r.left,height=r.bottom-r.top;
    SetWindowPos(w,NULL,(owner.left+owner.right-width)/2,(owner.top+owner.bottom-height)/2,
        width,height,SWP_NOZORDER);
    label(w,L"Windows x64     /     Direct3D 11",20,16,450);
    edit(w,TITLE_FIELD,L"Game name",p->title,48,47);
    edit(w,COMPANY_FIELD,L"Company",p->company,80,47);
    edit(w,VERSION_FIELD,L"Version",p->version,112,23);
    edit(w,ICON_FIELD,L"Icon (.ico)",p->icon,144,259);
    control(w,ICON_BROWSE,L"BUTTON",L"...",BS_PUSHBUTTON,438,144,42,24);
    label(w,L"Configuration",20,182,108);
    HWND mode=control(w,PROFILE_FIELD,L"COMBOBOX",L"",CBS_DROPDOWNLIST,128,178,352,120);
    ComboBox_AddString(mode,L"Release");
    ComboBox_AddString(mode,L"Debug");
    ComboBox_SetCurSel(mode,p->debug?1:0);
    label(w,L"Startup scene",20,216,108);
    HWND start=control(w,START_FIELD,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL,128,212,352,220);
    label(w,L"Scenes to include     /     Click a row to toggle",20,250,460);
    HWND maps=control(w,LEVELS_FIELD,L"LISTBOX",L"",LBS_MULTIPLESEL|WS_VSCROLL|WS_BORDER|LBS_NOINTEGRALHEIGHT,
        20,274,460,120);
    for(unsigned i=0;i<e->project.count;i++) {
        ComboBox_AddString(start,e->project.maps[i]);
        ListBox_AddString(maps,e->project.maps[i]);
        ListBox_SetSel(maps,!p->excluded[i],i);
    }
    ComboBox_SetCurSel(start,e->project.startup);
    const wchar_t *names[]={L"Console",L"Hot reload scripts",L"Pack assets",L"Compile scripts",
        L"Compile shaders",L"Strip unused assets",L"Script debug info"};
    unsigned values[]={p->console,p->hot_reload,p->packed,p->compile_scripts,p->compile_shaders,p->prune,p->symbols};
    for(int i=0;i<7;i++) {
        control(w,LOG_FIELD+i,L"BUTTON",names[i],BS_AUTOCHECKBOX,20+i%3*156,402+i/3*29,155,25);
        CheckDlgButton(w,LOG_FIELD+i,values[i]?BST_CHECKED:BST_UNCHECKED);
    }
    build_switches(w,0);
    control(w,IDCANCEL,L"BUTTON",L"Cancel",0,20,510,88,32);
    control(w,IDOK,L"BUTTON",L"Save",0,118,510,88,32);
    control(w,BUILD_NOW,L"BUTTON",L"Build",0,245,510,88,32);
    control(w,BUILD_RUN,L"BUTTON",L"Build && Run",BS_DEFPUSHBUTTON,343,510,137,32);
    return maps && start && mode;
}
