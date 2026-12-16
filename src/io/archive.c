#include "archive.h"

const Archive *archive_open(const wchar_t *path) {
    const Header *h=map_binary(path,S3_PAK);
    if(!h) return NULL;
    const Archive *a=(const Archive*)h;
    size_t cursor=h->count*sizeof(Entry);
    if(cursor>h->bytes || h->extra>1) goto fail;
    for(unsigned i=0;i<h->count;i++) {
        const Entry *e=&a->entries[i];
        if(e->offset!=cursor || !e->size || !e->name[0] || e->name[123]>h->extra ||
           (h->extra && e->name[122])) goto fail;
        cursor+=(e->size+3ull)&~3ull;
        if(cursor>h->bytes) goto fail;
    }
    if(cursor==h->bytes) return a;
fail:
    close_binary(h);
    return NULL;
}
const Entry *archive_entry(const Archive *a,const wchar_t *name) {
    if(!a || !name) return NULL;
    for(unsigned i=0;i<a->header.count;i++)
        if(!_wcsicmp(a->entries[i].name,name)) return a->entries+i;
    return NULL;
}
const void *archive_find(const Archive *a,const wchar_t *name,size_t *size) {
    const Entry *e=archive_entry(a,name);
    if(!e || !size || e->name[123]) return NULL;
    *size=e->size;
    return (const unsigned char*)a->entries+e->offset;
}
void archive_close(const Archive *a) {
    if(a) close_binary(&a->header);
}
