#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "container.h"

const Header *map_binary(const wchar_t *path,unsigned type) {
    if(!path) return NULL;
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,
                         NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER size;
    HANDLE mapping=NULL;
    if(GetFileSizeEx(f,&size) && size.QuadPart>=(LONGLONG)sizeof(Header) &&
       size.QuadPart<=UINT32_MAX)
        mapping=CreateFileMappingW(f,NULL,PAGE_READONLY,0,0,NULL);
    CloseHandle(f);
    if(!mapping) return NULL;
    const Header *h=MapViewOfFile(mapping,FILE_MAP_READ,0,0,0);
    CloseHandle(mapping);
    if(!h) return NULL;
    if(h->magic==S3_MAGIC && h->version==S3_VERSION && h->type==type &&
       !h->reserved && h->bytes==size.LowPart-sizeof(Header)) {
        uint32_t hash=hash_block(2166136261u,(Block){h,offsetof(Header,checksum)});
        if(hash_block(hash,(Block){h+1,h->bytes})==h->checksum) return h;
    }
    close_binary(h);
    return NULL;
}
void close_binary(const Header *h) {
    if(h) UnmapViewOfFile(h);
}
