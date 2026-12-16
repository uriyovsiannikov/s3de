#include "build.h"
static bool sources(Editor *e,const wchar_t *dir) {
    wchar_t search[260],source[260],target[260];
    if(!file_join(search,e->exe,L"*.hlsl*")) return false;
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
bool build_game(Editor *e,wchar_t *dir,wchar_t *target) {
    Profile p;
    wchar_t builds[260],source[260],name[80],root[260],archive[260];
    if(!profile_read(e,&p) || !file_join(builds,e->scene.root,L"Builds")) return false;
    if(!CreateDirectoryW(builds,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
    for(int i=1;;i++) {
        swprintf(name,80,L"%ls-%04d",p.title,i);
        if(!file_join(dir,builds,name)) return false;
        if(CreateDirectoryW(dir,NULL)) break;
        if(i>=9999 || GetLastError()!=ERROR_ALREADY_EXISTS) return false;
    }
    wcscpy(root,dir);
    if(p.packed) {
        wchar_t staging[260];
        if(!file_join(staging,builds,L"Intermediate")) return false;
        if(!CreateDirectoryW(staging,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
        swprintf(name,80,L"Cook-%lu-%llu",GetCurrentProcessId(),GetTickCount64());
        if(!file_join(root,staging,name) || !CreateDirectoryW(root,NULL)) return false;
    }
    bool native=false;
    if(!build_data(e,&p,root,&native) || (p.compile_shaders?!bake_shaders(root):!sources(e,dir))) return false;
    swprintf(name,80,L"%ls.s3pak",p.title);
    if(p.packed && (!file_join(archive,dir,name) || !package_game(root,archive))) return false;
    swprintf(name,80,L"%ls.exe",p.title);
    return file_join(source,e->exe,native?L"SamplePlayer.exe":L"Player.exe") &&
        file_join(target,dir,name) && CopyFileW(source,target,TRUE) && brand_game(target,&p);
}
bool export_game(Editor *e,wchar_t *dir) {
    wchar_t target[260];
    return build_game(e,dir,target);
}
