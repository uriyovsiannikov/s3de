#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <compressapi.h>
#include "archive.h"

bool archive_compress(Entry *entries,unsigned count,unsigned char *data,unsigned *length) {
    COMPRESSOR_HANDLE handle=NULL;
    if(!CreateCompressor(COMPRESS_ALGORITHM_XPRESS_HUFF,NULL,&handle)) return false;
    size_t base=count*sizeof(Entry),cursor=0;
    for(unsigned i=0;i<count;i++) {
        Entry *e=entries+i;
        unsigned char *src=data+e->offset-base;
        unsigned size=e->size;
        Arena temp;
        if(!arena_init(&temp,size+4ull)) { CloseCompressor(handle); return false; }
        SIZE_T written=0;
        bool smaller=size>4 && Compress(handle,src,size,temp.data+4,size-4,&written) && written+4<size;
        e->offset=(unsigned)(base+cursor);
        if(smaller) {
            memcpy(temp.data,&size,4);
            e->size=(unsigned)written+4;
            e->name[123]=1;
            memcpy(data+cursor,temp.data,e->size);
        } else memmove(data+cursor,src,size);
        cursor+=e->size;
        while(cursor%4) data[cursor++]=0;
        arena_free(&temp);
    }
    CloseCompressor(handle);
    *length=(unsigned)cursor;
    return true;
}
const void *archive_extract(const Archive *a,const wchar_t *name,Arena *scratch,size_t *size) {
    const Entry *entry=archive_entry(a,name);
    if(!entry || !size) return NULL;
    if(!entry->name[123]) return archive_find(a,name,size);
    if(!scratch || entry->size<=4) return NULL;
    const unsigned char *src=(const unsigned char*)a->entries+entry->offset;
    unsigned expanded;
    memcpy(&expanded,src,4);
    if(!expanded) return NULL;
    size_t mark=scratch->used;
    void *out=arena_take(scratch,expanded,16);
    if(!out) return NULL;
    DECOMPRESSOR_HANDLE handle=NULL;
    SIZE_T written=0;
    bool ok=CreateDecompressor(COMPRESS_ALGORITHM_XPRESS_HUFF,NULL,&handle) &&
        Decompress(handle,(void*)(src+4),entry->size-4,out,expanded,&written) && written==expanded;
    if(handle) CloseDecompressor(handle);
    if(!ok) { scratch->used=mark; return NULL; }
    *size=expanded;
    return out;
}
