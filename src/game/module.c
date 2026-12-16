#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/module.h"
#include <wchar.h>

void module_close(GameModule *m) {
    if(m->handle) FreeLibrary(m->handle);
    if(m->copy[0]) DeleteFileW(m->copy);
    *m=(GameModule){0};
}
bool module_refresh(GameModule *m,const wchar_t *path,unsigned bytes) {
    static LONG sequence;
    wchar_t file[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA attrs;
    if(!m || !path) return false;
    DWORD length=GetFullPathNameW(path,MAX_PATH,file,NULL);
    if(!length || length>=MAX_PATH || !GetFileAttributesExW(file,GetFileExInfoStandard,&attrs)) return false;
    FILETIME time=attrs.ftLastWriteTime;
    uint64_t stamp=((uint64_t)time.dwHighDateTime<<32)|time.dwLowDateTime;
    if(m->handle && m->stamp==stamp && !wcscmp(file,m->file)) return bytes==m->state_bytes;
    GameModule next={.stamp=stamp,.state_bytes=bytes};
    wcscpy(next.file,file);
    int n=swprintf(next.copy,MAX_PATH,L"%ls.%lu.%ld.dll",file,GetCurrentProcessId(),
                   InterlockedIncrement(&sequence));
    if(n<=0 || n>=MAX_PATH || !CopyFileW(file,next.copy,TRUE)) return false;
    next.handle=LoadLibraryExW(next.copy,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    typedef const GameAPI *(*Query)(void);
    Query query=next.handle?(Query)(void*)GetProcAddress(next.handle,"s3_game"):NULL;
    const GameAPI *api=query?query():NULL;
    if(!api || api->abi!=GAME_ABI || api->state_bytes!=bytes || !api->step) {
        module_close(&next);
        return false;
    }
    next.step=api->step;
    module_close(m);
    *m=next;
    return true;
}
