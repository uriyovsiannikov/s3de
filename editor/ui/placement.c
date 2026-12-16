#include "ui.h"

void save_placement(Editor *e) {
    WINDOWPLACEMENT p={.length=sizeof(p)};
    wchar_t file[260];
    if(!GetWindowPlacement(e->window,&p) || !file_join(file,e->exe,L"window.s3layout")) return;
    p.showCmd=IsZoomed(e->window) || (p.flags&WPF_RESTORETOMAXIMIZED)?SW_SHOWMAXIMIZED:SW_SHOWNORMAL;
    p.flags=0;
    save_write(file,1,&p,sizeof(p));
}
void show_editor(Editor *e,int show) {
    wchar_t file[260];
    WINDOWPLACEMENT p;
    if(show==SW_SHOWNORMAL && file_join(file,e->exe,L"window.s3layout") &&
       save_read(file,1,&p,sizeof(p)) && p.length==sizeof(p) &&
       (p.showCmd==SW_SHOWNORMAL || p.showCmd==SW_SHOWMAXIMIZED) &&
       MonitorFromRect(&p.rcNormalPosition,MONITOR_DEFAULTTONULL) &&
       SetWindowPlacement(e->window,&p)) return;
    ShowWindow(e->window,show==SW_SHOWNORMAL?SW_SHOWMAXIMIZED:show);
}
