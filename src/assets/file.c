#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "file.h"

char *read_text(Arena *scratch,const wchar_t *path) {
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,
                            FILE_FLAG_SEQUENTIAL_SCAN,NULL);
    if(file==INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER size;
    char *text=NULL;
    if(GetFileSizeEx(file,&size) && size.QuadPart>0 && size.QuadPart<=64*1024*1024) {
        DWORD n=size.LowPart,actual;
        text=TAKE(scratch,char,n+1);
        if(text && ReadFile(file,text,n,&actual,NULL) && actual==n && !memchr(text,0,n))
            text[n]=0;
        else text=NULL;
    }
    CloseHandle(file);
    return text;
}
