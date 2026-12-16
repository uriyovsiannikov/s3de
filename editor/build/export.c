#include "../project/project.h"
bool package_game(const wchar_t *,const wchar_t *);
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
    wchar_t staging[260],archive[260];
    if(!file_join(staging,builds,L"Intermediate")) return false;
    if(!CreateDirectoryW(staging,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
    wchar_t root[260];
    if(!file_join(root,staging,name) || !CreateDirectoryW(root,NULL)) return false;
    bool native=false;
    if(!file_join(target,root,L"game.s3project") || !write_project(e,target,&native) ||
       !bake_shaders(root) || !file_join(archive,dir,L"Game.s3pak") || !package_game(root,archive)) return false;
    return file_join(source,e->exe,native?L"SamplePlayer.exe":L"Player.exe") &&
        file_join(target,dir,L"Game.exe") && CopyFileW(source,target,TRUE);
}
bool runtime_assets(Editor *e,unsigned kind,const wchar_t *dir) {
    if(kind!=HARBOR && kind!=MERIDIAN) return true;
    const wchar_t *files[]={L"demo.s3pak",L"pine.s3geo",L"beacon.s3s"};
    wchar_t src[260],dst[260],a[260],b[260];
    if(!file_join(a,e->exe,L"assets") || !file_join(b,dir,L"Assets")) return false;
    for(int i=0;i<(kind==HARBOR?3:1);i++) {
        if(!file_join(src,a,files[i]) || !file_join(dst,b,files[i])) return false;
        if(i==2) {
            if(!file_join(dst,b,L"beacon.s3bc") || !script_cook(src,dst,NULL)) return false;
            continue;
        }
        if(!CopyFileW(src,dst,TRUE) && GetLastError()!=ERROR_FILE_EXISTS) return false;
    }
    return true;
}
