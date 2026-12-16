#include "project.h"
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
    bool native=false;
    if(!file_join(target,dir,L"game.s3project") || !write_project(e,target,&native)) return false;
    if(!file_join(source,e->exe,native?L"SamplePlayer.exe":L"Player.exe") || !file_join(target,dir,L"Game.exe") ||
       !CopyFileW(source,target,TRUE) || !transfer(e,dir,L"*.hlsl*")) return false;
    transfer(e,dir,L"*.s3c");
    return true;
}
bool runtime_assets(Editor *e,unsigned kind,const wchar_t *dir) {
    if(kind!=HARBOR && kind!=MERIDIAN) return true;
    const wchar_t *files[]={L"demo.s3pak",L"pine.s3geo",L"beacon.s3s"};
    wchar_t src[260],dst[260],a[260],b[260];
    if(!file_join(a,e->exe,L"assets") || !file_join(b,dir,L"Assets")) return false;
    for(int i=0;i<(kind==HARBOR?3:1);i++) {
        if(!file_join(src,a,files[i]) || !file_join(dst,b,files[i])) return false;
        if(!CopyFileW(src,dst,TRUE) && GetLastError()!=ERROR_FILE_EXISTS) return false;
    }
    return true;
}
