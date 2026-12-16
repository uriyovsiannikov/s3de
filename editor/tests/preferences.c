#include "../ui/ui.h"
bool test_preferences(Editor *e,const wchar_t *temp) {
    wchar_t exe[260];
    wcscpy(exe,e->exe);
    wcscpy(e->exe,temp);
    bool smoke=e->smoke;
    e->smoke=false;
    struct Preferences before=e->prefs;
    e->prefs.theme=2;
    e->prefs.keys[14]='K';
    preferences_save(e);
    e->prefs=(struct Preferences){0};
    preferences_load(e);
    bool ok=e->prefs.theme==2 && e->prefs.keys[14]=='K' && !wcscmp(e->prefs.recent[0],e->file);
    e->prefs=before;
    e->smoke=smoke;
    e->layout.left=277;
    e->layout.grid=true;
    dock_tab(e,CONSOLE,1);
    layout_save(e);
    reset_layout(e);
    layout_load(e);
    ok=ok && e->layout.active[1]==CONSOLE && e->layout.left==277 && e->layout.grid;
    reset_layout(e);
    resize_editor(e);
    wcscpy(e->exe,exe);
    return ok;
}
