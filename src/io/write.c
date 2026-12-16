#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include "container.h"

static bool write_block(HANDLE f,Block b) {
    DWORD n;
    return !b.bytes || (WriteFile(f,b.data,b.bytes,&n,NULL) && n==b.bytes);
}
bool write_binary(const wchar_t *path,unsigned type,unsigned count,unsigned extra,Block a,Block b) {
    if(!path || !*path || a.bytes>UINT32_MAX-sizeof(Header) ||
       b.bytes>UINT32_MAX-sizeof(Header)-a.bytes) return false;
    Header h={S3_MAGIC,S3_VERSION,type,a.bytes+b.bytes,count,extra,0,0};
    uint32_t hash=hash_block(2166136261u,(Block){&h,offsetof(Header,checksum)});
    h.checksum=hash_block(hash_block(hash,a),b);
    wchar_t temporary[MAX_PATH];
    int length=swprintf(temporary,MAX_PATH,L"%ls.%lu.%lu.tmp",path,
                         GetCurrentProcessId(),GetCurrentThreadId());
    if(length<=0 || length>=MAX_PATH) return false;
    HANDLE f=CreateFileW(temporary,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE) return false;
    bool ok=write_block(f,(Block){&h,sizeof(h)}) && write_block(f,a) &&
            write_block(f,b) && FlushFileBuffers(f);
    if(!CloseHandle(f)) ok=false;
    if(ok && MoveFileExW(temporary,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileW(temporary);
    return false;
}
