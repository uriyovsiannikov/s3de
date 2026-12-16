#include "project.h"
bool copy_dependencies(Editor *,const wchar_t *,bool);
static bool transfer(Editor *e,const wchar_t *dir,const wchar_t *mask) {
    wchar_t search[260],source[260],target[260];
    if(!file_join(search,e->exe,mask)) return false;
    WIN32_FIND_DATAW data;
    HANDLE h=FindFirstFileW(search,&data);
    if(h==INVALID_HANDLE_VALUE) return false;
    bool ok=true;
    do {
        if(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) continue;
        ok=file_join(source,e->exe,data.cFileName) && file_join(target,dir,data.cFileName) &&
           CopyFileW(source,target,TRUE);
    } while(ok && FindNextFileW(h,&data));
    FindClose(h);
    return ok;
}
bool export_game(Editor *e,wchar_t *dir) {
    wchar_t builds[260],source[260],target[260],name[40];
    if(!file_join(builds,e->scene.root,L"Builds")) return false;
    if(!CreateDirectoryW(builds,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
    for(int i=1;;i++) {
        swprintf(name,40,L"Game-%04d",i);
        if(!file_join(dir,builds,name)) return false;
        if(CreateDirectoryW(dir,NULL)) break;
        if(i>=9999 || GetLastError()!=ERROR_ALREADY_EXISTS) return false;
    }
    if(!file_join(source,e->exe,L"Player.exe") || !file_join(target,dir,L"Game.exe") ||
       !CopyFileW(source,target,TRUE) || !transfer(e,dir,L"*.hlsl*")) return false;
    transfer(e,dir,L"*.s3c");
    if(!file_join(target,dir,L"game.s3project") || !copy_dependencies(e,dir,false)) return false;
    Arena scratch;
    if(!arena_init(&scratch,sizeof(Document))) return false;
    Document *baked=TAKE(&scratch,Document,1);
    *baked=*e->doc;
    for(unsigned i=0;i<OBJECTS;i++) *baked->items[i].prefab=0;
    bool ok=stage_write(target,baked);
    arena_free(&scratch);
    return ok;
}
