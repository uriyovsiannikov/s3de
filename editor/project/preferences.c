#include "../core/editor.h"
#include <string.h>

void preferences_load(Editor *e) {
    wchar_t path[260];
    struct Preferences p;
    reset_keys(e);
    if(e->smoke || !file_join(path,e->exe,L"preferences.s3layout") ||
       !save_read(path,1,&p,sizeof(p)) || p.theme>2) return;
    for(int i=0;i<5;i++) if(p.recent[i][259]) return;
    for(int i=0;i<20;i++) if(!p.keys[i] || p.keys[i]>=1024) return;
    e->prefs=p;
}
void preferences_save(Editor *e) {
    wchar_t path[260];
    if(!e->smoke && file_join(path,e->exe,L"preferences.s3layout"))
        save_write(path,1,&e->prefs,sizeof(e->prefs));
}
void remember_project(Editor *e) {
    if(!*e->file) return;
    wchar_t (*list)[260]=e->prefs.recent;
    int index=0;
    while(index<4 && _wcsicmp(e->file,list[index])) index++;
    memmove(list+1,list,index*sizeof(*list));
    wcscpy(list[0],e->file);
    preferences_save(e);
}
