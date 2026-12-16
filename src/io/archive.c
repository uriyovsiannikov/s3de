#include "archive.h"

const Archive *archive_open(const wchar_t *path) {
    const Header *h=map_binary(path,S3_PAK);
    if(!h) return NULL;
    const Archive *a=(const Archive*)h;
    size_t cursor=h->count*sizeof(Entry);
    if(cursor>h->bytes || h->extra) goto fail;
    for(unsigned i=0;i<h->count;i++) {
        const Entry *e=&a->entries[i];
        if(e->offset!=cursor || !e->size || !e->name[0] || e->name[123]) goto fail;
        cursor+=(e->size+3ull)&~3ull;
        if(cursor>h->bytes) goto fail;
    }
    if(cursor==h->bytes) return a;
fail:
    close_binary(h);
    return NULL;
}
const void *archive_find(const Archive *a,const wchar_t *name,size_t *size) {
    if(!a || !name || !size) return NULL;
    for(unsigned i=0;i<a->header.count;i++) {
        const Entry *e=&a->entries[i];
        if(!_wcsicmp(e->name,name)) {
            *size=e->size;
            return (const unsigned char*)a->entries+e->offset;
        }
    }
    return NULL;
}
void archive_close(const Archive *a) {
    if(a) close_binary(&a->header);
}
