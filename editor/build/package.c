#include "../project/project.h"

enum { MAX_MEMBERS=65536 };
static const wchar_t *folders[]={L"Scenes",L"Assets\\Audio",L"Assets\\Models",L"Assets\\Textures",
    L"Assets\\Materials",L"Assets\\Prefabs",L"Scripts",L"Settings",L"Builds",L"Assets",L""};
static bool gather(wchar_t *names,wchar_t **paths,unsigned *n,const wchar_t *folder) {
    wchar_t search[260];
    if(!file_join(search,folder,L"*")) return false;
    WIN32_FIND_DATAW data;
    HANDLE h=FindFirstFileW(search,&data);
    if(h==INVALID_HANDLE_VALUE) return false;
    bool ok=true;
    do {
        if(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) continue;
        if(*n>=MAX_MEMBERS || !column_commit(names,(*n+1)*260*sizeof(wchar_t))) { ok=false; break; }
        wchar_t *file=names+260*(*n);
        if(!file_join(file,folder,data.cFileName)) { ok=false; break; }
        paths[(*n)++]=file;
    } while(FindNextFileW(h,&data));
    ok=ok && GetLastError()==ERROR_NO_MORE_FILES;
    FindClose(h);
    return ok;
}
bool package_game(const wchar_t *root,const wchar_t *output) {
    Arena a;
    if(!arena_init(&a,MAX_MEMBERS*sizeof(wchar_t *))) return false;
    wchar_t **paths=TAKE(&a,wchar_t*,MAX_MEMBERS);
    wchar_t *names=arena_column(&a,MAX_MEMBERS*260*sizeof(wchar_t));
    unsigned n=0;
    bool ok=paths && names;
    wchar_t dir[260];
    for(unsigned i=0;ok && i<sizeof(folders)/sizeof(*folders);i++) {
        ok=file_join(dir,root,folders[i]) && gather(names,paths,&n,*folders[i]?dir:root);
    }
    if(ok) ok=archive_project(output,root,paths,n);
    arena_free(&a);
    return ok;
}
