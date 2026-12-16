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
bool load_map(Editor *e,const wchar_t *path,unsigned active) {
    Project p;
    wchar_t root[260],old[260];
    if(!file_root(root,path) || !open_document(path,&p,&active,e->doc)) return false;
    const wchar_t *dir=wcsrchr(root,L'\\');
    if(!p.count && dir && !_wcsicmp(dir+1,L"Scenes")) root[dir-root]=0;
    wcscpy(old,e->scene.root);
    generated_close(&e->scene);
    stage_clear(&e->scene);
    wcscpy(e->scene.root,root);
    if(!sync_scene(e)) {
        stage_clear(&e->scene);
        wcscpy(e->scene.root,old);
        restore(e);
        return false;
    }
    e->project=p; e->active_map=active;
    if(p.count) { if(path!=e->file) wcscpy(e->file,path); }
    else *e->file=0;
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
    notice(e,p.count?L"Project opened":L"Imported scene. Save as a new project to keep the original.");
    if(!p.count) e->dirty=true;
    return true;
}
bool project_load(Editor *e,const wchar_t *path) {
    wchar_t file[260];
    for(unsigned i=0;i<e->project.count;i++) if(map_path(file,e->scene.root,e->project.maps[i]) &&
        !_wcsicmp(file,path)) return load_map(e,e->file,i);
    wchar_t folder[260],root[260],search[260];
    const wchar_t *ext=wcsrchr(path,L'.');
    if(ext && !_wcsicmp(ext,L".s3scene") && file_root(folder,path) &&
       file_root(root,folder) && !_wcsicmp(wcsrchr(folder,L'\\')+1,L"Scenes") &&
       file_join(search,root,L"*.s3project")) {
        WIN32_FIND_DATAW f;
        HANDLE h=FindFirstFileW(search,&f);
        if(h!=INVALID_HANDLE_VALUE) {
            do {
                Project candidate;
                if(!file_join(file,root,f.cFileName) || !manifest_read(file,&candidate)) continue;
                for(unsigned i=0;i<candidate.count;i++) if(!_wcsicmp(candidate.maps[i],wcsrchr(path,L'\\')+1)) {
                    FindClose(h);
                    return load_map(e,file,i);
                }
            } while(FindNextFileW(h,&f));
            FindClose(h);
        }
    }
    return load_map(e,path,UINT32_MAX);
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
typedef struct { const wchar_t *src,*dst; } SoundCopy;
static bool copy_sound(void *context,const wchar_t *name) {
    SoundCopy *copy=context;
    wchar_t file[260],out[260];
    if(!resource_path(file,copy->src,name) || !resource_target(out,copy->dst,name)) return false;
    Wave wave;
    if(!wave_open(&wave,file)) return false;
    wave_close(&wave);
    return CopyFileW(file,out,TRUE) || same_contents(file,out);
}
bool sound_dependencies(const wchar_t *file,const wchar_t *root,const wchar_t *dir) {
    SoundCopy copy={root,dir};
    return script_sounds(file,copy_sound,&copy);
}
bool dependencies(Editor *e,const Document *d,const wchar_t *dir,bool authoring) {
    for(unsigned i=0;i<OBJECTS;i++) {
        const Object *o=d->items+i;
        if(!o->mask) continue;
        const wchar_t *names[]={o->model,o->texture,o->script,o->prefab};
        for(int j=0;j<(authoring?4:3);j++) if(*names[j]) {
            wchar_t src[260],dst[260];
            if(!resource_path(src,e->scene.root,names[j]) || !resource_target(dst,dir,names[j])) return false;
            if(j==2 && _wcsicmp(dir,e->scene.root) && !sound_dependencies(src,e->scene.root,dir)) return false;
            if(_wcsicmp(src,dst) && !CopyFileW(src,dst,TRUE) && !same_contents(src,dst)) return false;
        }
    }
    return true;
}
void autosave(Editor *e) {
    ULONGLONG now=GetTickCount64();
    if(now<e->autosave) return;
    e->autosave=now+60000;
    if(!e->dirty || e->running || e->drag || e->input) return;
    wchar_t file[260];
    bool ok;
    if(e->project.count) {
        wchar_t name[110],scenes[260];
        swprintf(name,110,L"%ls.auto.s3scene",e->project.maps[e->active_map]);
        ok=file_join(scenes,e->scene.root,L"Scenes") && file_join(file,scenes,name);
    } else ok=file_join(file,e->scene.root,L"Untitled.auto.s3scene");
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
    if(cmd==NEW_PROJECT) { home(e,CREATE_PROJECT,0); return; }
    if(cmd==OPEN_PROJECT && !confirm_discard(e)) return;
    wchar_t file[260]={0};
    if(cmd==OPEN_PROJECT) {
        if(choose_file(e,file,false,L"S3DE projects and scenes\0*.s3project;*.s3scene\0\0",NULL) &&
           !project_load(e,file)) notice(e,L"Could not open project or scene");
        return;
    }
    if(cmd==SAVE_PROJECT && *e->file) wcscpy(file,e->file);
    else if(!choose_file(e,file,true,L"S3DE project\0*.s3project\0\0",L"s3project")) return;
    if(e->project.count>1 && _wcsicmp(file,e->file)) {
        wchar_t root[260];
        if(file_root(root,file) && !_wcsicmp(root,e->scene.root)) {
            notice(e,L"Save multi-scene projects in a separate directory");
            return;
        }
    }
    if(!project_save(e,file)) notice(e,L"Project operation failed");
}
