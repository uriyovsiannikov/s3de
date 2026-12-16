#include "../assets/assets.h"

bool test_reload(Editor *e) {
    wchar_t file[260],backup[260];
    const wchar_t *leaf=current(e)->texture;
    if(!resource_path(file,e->scene.root,leaf) || !file_join(backup,e->scene.root,L"original.tmp")
        || !CopyFileW(file,backup,TRUE)) return false;
    unsigned slot=stage_mesh(&e->scene,leaf,true);
    unsigned revision=stage_revision(&e->scene,slot,true);
    if(!revision) return false;
    FILE *f=_wfopen(file,L"wb");
    if(!f || fclose(f)) return false;
    asset_poll(e);
    if(stage_mesh(&e->scene,leaf,true)!=slot || stage_revision(&e->scene,slot,true)!=revision || !draw_view(e,0)) return false;
    if(!CopyFileW(backup,file,FALSE)) return false;
    HANDLE h=CreateFileW(file,FILE_WRITE_ATTRIBUTES,0,NULL,OPEN_EXISTING,0,NULL);
    if(h==INVALID_HANDLE_VALUE) return false;
    FILETIME stamp;
    GetSystemTimeAsFileTime(&stamp);
    stamp.dwLowDateTime^=0x10000000;
    BOOL ok=SetFileTime(h,NULL,NULL,&stamp);
    CloseHandle(h);
    asset_poll(e);
    unsigned fresh=stage_mesh(&e->scene,leaf,true);
    return ok && fresh==slot && stage_revision(&e->scene,slot,true)>revision && draw_view(e,0);
}
