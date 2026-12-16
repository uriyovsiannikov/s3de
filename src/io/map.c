#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "mount.h"

const Header *map_binary(const wchar_t *path,unsigned type) {
    if(!path) return NULL;
    size_t bytes;
    const Header *member=project_member(path,&bytes);
    if(member) return valid_binary(member,bytes,type)?member:NULL;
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
    if(valid_binary(h,size.LowPart,type)) return h;
    close_binary(h);
    return NULL;
}
bool valid_binary(const Header *h,size_t size,unsigned type) {
    if(size<sizeof(Header)) return false;
    if(h->magic==S3_MAGIC && h->version==S3_VERSION && h->type==type &&
       !h->reserved && h->bytes==size-sizeof(Header)) {
        uint32_t hash=hash_block(2166136261u,(Block){h,offsetof(Header,checksum)});
        if(hash_block(hash,(Block){h+1,h->bytes})==h->checksum) return true;
    }
    return false;
}
void close_binary(const Header *h) {
    if(h && !project_borrowed(h)) UnmapViewOfFile(h);
}
