#pragma once
#include <windows.h>
#include <stdbool.h>
#include <wchar.h>

static inline HANDLE watch_shaders(void) {
    wchar_t path[MAX_PATH];
    DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!n || n>=MAX_PATH) return INVALID_HANDLE_VALUE;
    wchar_t *leaf=wcsrchr(path,L'\\');
    if(!leaf) return INVALID_HANDLE_VALUE;
    leaf[1]=0;
    return FindFirstChangeNotificationW(path,FALSE,FILE_NOTIFY_CHANGE_FILE_NAME|
        FILE_NOTIFY_CHANGE_LAST_WRITE|FILE_NOTIFY_CHANGE_SIZE);
}
static inline bool shader_change(HANDLE watch) {
    if(watch==INVALID_HANDLE_VALUE) return true;
    if(WaitForSingleObject(watch,0)!=WAIT_OBJECT_0) return false;
    FindNextChangeNotification(watch);
    return true;
}
