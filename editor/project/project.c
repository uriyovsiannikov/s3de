#include "project.h"
#include <commdlg.h>
#include <string.h>

bool choose_file(Editor *e,wchar_t *file,bool save,const wchar_t *filter,const wchar_t *ext) {
    OPENFILENAMEW dialog={.lStructSize=sizeof(dialog),.hwndOwner=e->window,.lpstrFilter=filter,
        .lpstrFile=file,.nMaxFile=260,.lpstrDefExt=ext,.lpstrInitialDir=e->scene.root,
        .Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST)};
    return save?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog);
}
bool confirm_discard(Editor *e) {
    return !e->dirty || e->smoke || MessageBoxW(e->window,L"Discard unsaved changes?",
        L"S3DE Editor",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES;
}
bool project_load(Editor *e,const wchar_t *path) {
    wchar_t root[260],old[260];
    if(!file_root(root,path) || !stage_read(path,e->doc)) return false;
    wcscpy(old,e->scene.root);
    stage_clear(&e->scene);
    wcscpy(e->scene.root,root);
    if(!sync_scene(e)) {
        stage_clear(&e->scene);
        wcscpy(e->scene.root,old);
        restore(e);
        return false;
    }
    wcscpy(e->file,path);
    e->camera=e->doc->camera;
    memset(e->scroll,0,sizeof(e->scroll));
    e->game=false;
    e->tool=MOVE_TOOL;
    e->clipboard=(Object){0};
    e->node_count=0; *e->script=0;
    memset(e->collapsed,0,sizeof(e->collapsed));
    *e->filter=0;
    select_item(e,NO_ID,false);
    history_reset(e);
    refresh_files(e);
    remember_project(e);
    notice(e,L"Project opened");
    return true;
}
static bool same_contents(const wchar_t *a,const wchar_t *b) {
    FILE *src=_wfopen(a,L"rb"),*dst=_wfopen(b,L"rb");
    bool ok=src && dst;
    while(ok) {
        char x[8192],y[8192];
        size_t n=fread(x,1,sizeof(x),src);
        ok=fread(y,1,sizeof(y),dst)==n && !memcmp(x,y,n) && !ferror(src) && !ferror(dst);
        if(n<sizeof(x)) break;
    }
    if(src) fclose(src);
    if(dst) fclose(dst);
    return ok;
}
bool copy_dependencies(Editor *e,const wchar_t *dir,bool authoring) {
    for(unsigned i=0;i<OBJECTS;i++) {
        Object *o=e->doc->items+i;
        if(!o->mask) continue;
        const wchar_t *names[]={o->model,o->texture,o->script,e->doc->items[i].prefab};
        for(int j=0;j<(authoring?4:3);j++) if(*names[j]) {
            wchar_t src[260],dst[260];
            if(!file_join(src,e->scene.root,names[j]) || !file_join(dst,dir,names[j])) return false;
            if(_wcsicmp(src,dst) && !CopyFileW(src,dst,TRUE) && !same_contents(src,dst)) return false;
        }
    }
    return true;
}
bool project_save(Editor *e,const wchar_t *path) {
    wchar_t root[260];
    if(!file_root(root,path) || !copy_dependencies(e,root,true) || !stage_write(path,e->doc)) return false;
    if(path!=e->file) wcscpy(e->file,path);
    if(_wcsicmp(e->scene.root,root)) {
        stage_clear(&e->scene);
        wcscpy(e->scene.root,root);
        if(!sync_scene(e)) return false;
    }
    e->dirty=false;
    refresh_files(e);
    remember_project(e);
    notice(e,L"Project saved");
    return true;
}
void autosave(Editor *e) {
    ULONGLONG now=GetTickCount64();
    if(now<e->autosave) return;
    e->autosave=now+60000;
    if(!e->dirty || e->running || e->drag || e->input) return;
    wchar_t file[260];
    bool ok;
    if(*e->file) {
        ok=wcslen(e->file)<241;
        if(ok) swprintf(file,260,L"%ls.auto.s3project",e->file);
    } else ok=file_join(file,e->scene.root,L"Untitled.auto.s3project");
    if(!ok || !stage_write(file,e->doc)) notice(e,L"Autosave failed");
    else notice(e,L"Recovery copy saved");
}
void project_command(Editor *e,int cmd) {
    if(e->running) return;
    if(cmd==EXPORT_GAME) {
        wchar_t dir[260];
        if(export_game(e,dir)) notice(e,dir);
        else notice(e,L"Build failed. Check project assets and Player.exe.");
        return;
    }
    if((cmd==OPEN_PROJECT || cmd==NEW_PROJECT) && !confirm_discard(e)) return;
    if(cmd==NEW_PROJECT) {
        stage_clear(&e->scene);
        memset(e->collapsed,0,sizeof(e->collapsed));
        memset(e->scroll,0,sizeof(e->scroll));
        e->clipboard=(Object){0};
        *e->filter=0;
        e->game=false;
        e->tool=MOVE_TOOL;
        refresh_files(e);
        memset(e->doc,0,sizeof(*e->doc));
        e->camera=e->doc->camera=(Camera){{0,3,-7},0,-.25f};
        e->doc->sun=(Vec3){.5f,.8f,-.2f};
        e->doc->items[0]=object_default(L"Cube",(Vec3){0,1,0});
        select_item(e,0,false);
        *e->file=*e->script=0;
        e->node_count=0;
        sync_scene(e); history_reset(e);
        e->dirty=true;
        notice(e,L"New project");
        return;
    }
    wchar_t file[260]={0};
    if(cmd==SAVE_PROJECT && *e->file) wcscpy(file,e->file);
    else if(!choose_file(e,file,cmd!=OPEN_PROJECT,L"S3DE project\0*.s3project\0\0",L"s3project")) return;
    if(!(cmd==OPEN_PROJECT?project_load(e,file):project_save(e,file))) notice(e,L"Project operation failed");
}
