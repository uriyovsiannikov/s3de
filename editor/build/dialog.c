#include "dialog.h"
#include <commdlg.h>

static bool save_options(HWND w,Editor *e) {
    Profile p={0};
    GetDlgItemTextW(w,TITLE_FIELD,p.title,48);
    GetDlgItemTextW(w,COMPANY_FIELD,p.company,48);
    GetDlgItemTextW(w,VERSION_FIELD,p.version,24);
    GetDlgItemTextW(w,ICON_FIELD,p.icon,260);
    p.debug=ComboBox_GetCurSel(GetDlgItem(w,PROFILE_FIELD))==1;
    p.console=IsDlgButtonChecked(w,LOG_FIELD)==BST_CHECKED;
    p.hot_reload=IsDlgButtonChecked(w,RELOAD_FIELD)==BST_CHECKED;
    p.packed=IsDlgButtonChecked(w,PACK_FIELD)==BST_CHECKED;
    p.compile_scripts=IsDlgButtonChecked(w,SCRIPTS_FIELD)==BST_CHECKED;
    p.compile_shaders=IsDlgButtonChecked(w,SHADERS_FIELD)==BST_CHECKED;
    p.prune=IsDlgButtonChecked(w,PRUNE_FIELD)==BST_CHECKED;
    p.symbols=IsDlgButtonChecked(w,SYMBOLS_FIELD)==BST_CHECKED;
    unsigned start=ComboBox_GetCurSel(GetDlgItem(w,START_FIELD));
    for(unsigned i=0;i<e->project.count;i++)
        p.excluded[i]=ListBox_GetSel(GetDlgItem(w,LEVELS_FIELD),i)!=1;
    if(start>=e->project.count || p.excluded[start] || !profile_valid(&p) ||
       (*p.icon && GetFileAttributesW(p.icon)==INVALID_FILE_ATTRIBUTES)) return false;
    Project next=e->project;
    next.startup=start;
    if(!manifest_write(e->file,&next)) return false;
    if(!profile_save(e,&p)) { manifest_write(e->file,&e->project); return false; }
    e->project=next;
    return true;
}
static INT_PTR CALLBACK procedure(HWND w,UINT msg,WPARAM key,LPARAM data) {
    if(msg==WM_INITDIALOG) {
        Editor *e=(Editor *)data;
        SetWindowLongPtrW(w,DWLP_USER,data);
        SetWindowTextW(w,L"Build Settings");
        Profile p;
        if(!profile_read(e,&p) || !build_controls(w,e,&p)) EndDialog(w,-1);
        else if(e->map_test) PostMessageW(w,WM_COMMAND,BUILD_RUN,0);
        else if(e->window_test) PostMessageW(w,WM_COMMAND,IDCANCEL,0);
        return TRUE;
    }
    if(msg!=WM_COMMAND) return FALSE;
    Editor *e=(Editor *)GetWindowLongPtrW(w,DWLP_USER);
    int id=LOWORD(key);
    if(id==ICON_BROWSE) {
        wchar_t file[260]={0};
        OPENFILENAMEW dlg={.lStructSize=sizeof(dlg),.hwndOwner=w,.lpstrFile=file,.nMaxFile=260,
            .lpstrFilter=L"Windows icon\0*.ico\0\0",.Flags=OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST};
        if(GetOpenFileNameW(&dlg)) SetDlgItemTextW(w,ICON_FIELD,file);
    } else if(id==PROFILE_FIELD && HIWORD(key)==CBN_SELCHANGE) {
        build_switches(w,id);
    } else if(id==PACK_FIELD || id==SCRIPTS_FIELD) {
        build_switches(w,id);
    } else if(id==IDCANCEL) EndDialog(w,id);
    else if(id==IDOK || id==BUILD_NOW || id==BUILD_RUN) {
        if(save_options(w,e)) EndDialog(w,id);
        else if(e->smoke) EndDialog(w,-1);
        else MessageBoxW(w,L"Include the startup scene. Check the game name, icon, version (1.0.0) and folder permissions.",
                         L"Could not save settings",MB_ICONWARNING);
    } else return FALSE;
    return TRUE;
}
int build_settings(Editor *e) {
    if(!e->project.count && !e->window_test) project_command(e,SAVE_AS);
    if(!e->project.count && !e->window_test) return IDCANCEL;
    struct { DLGTEMPLATE d; WORD menu,cls,title; } layout={
        .d={.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME,.cx=300,.cy=300}};
    INT_PTR result=DialogBoxIndirectParamW(GetModuleHandleW(NULL),&layout.d,e->window,procedure,(LPARAM)e);
    if(result==BUILD_NOW || result==BUILD_RUN) {
        wchar_t dir[260],file[260];
        if(!build_game(e,dir,file)) { notice(e,L"Build failed. Check dependencies and output path."); return -1; }
        else if(result==BUILD_RUN && !build_launch(e,dir,file)) {
            notice(e,L"Could not start the exported game");
            return -1;
        }
        else notice(e,dir);
    } else if(result==IDOK) notice(e,L"Build settings saved");
    else if(result<0) notice(e,L"Could not open build settings");
    return (int)result;
}
