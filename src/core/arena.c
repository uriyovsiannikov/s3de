#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/arena.h"

bool account_arena(size_t,bool);

bool arena_init(Arena *a,size_t n) {
    *a=(Arena){0};
    if(!n || !account_arena(n,true)) return false;
    a->data=VirtualAlloc(NULL,n,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    if(!a->data) account_arena(n,false);
    else a->capacity=n;
    return a->data!=NULL;
}
void *arena_take(Arena *a,size_t n,size_t align) {
    if(!a->data || !align || (align&(align-1))) return NULL;
    size_t pad=(-(uintptr_t)(a->data+a->used))&(align-1);
    size_t left=a->capacity-a->used;
    if(pad>left || n>left-pad) return NULL;
    a->used+=pad+n;
    return a->data+a->used-n;
}
typedef struct Pages {
    struct Pages *next;
    size_t reserved,committed,charges;
} Pages;
enum { PAGE_BYTES=4096 };
void *arena_column(Arena *a,size_t reserve) {
    if(!a || !a->data || !reserve || reserve>SIZE_MAX-PAGE_BYTES) return NULL;
    Pages *p=VirtualAlloc(NULL,reserve+PAGE_BYTES,MEM_RESERVE,PAGE_READWRITE);
    if(!p) return NULL;
    if(!VirtualAlloc(p,PAGE_BYTES,MEM_COMMIT,PAGE_READWRITE) || !account_arena(PAGE_BYTES,true)) {
        VirtualFree(p,0,MEM_RELEASE);
        return NULL;
    }
    *p=(Pages){a->pages,reserve,0,0};
    a->pages=p;
    return (unsigned char*)p+PAGE_BYTES;
}
bool column_commit(void *column,size_t bytes) {
    if(!column) return false;
    Pages *p=(Pages*)((unsigned char*)column-PAGE_BYTES);
    if(bytes>p->reserved) return false;
    size_t end=(bytes+PAGE_BYTES-1)&~(size_t)(PAGE_BYTES-1);
    if(end<=p->committed) return true;
    size_t n=end-p->committed;
    if(!account_arena(n,true)) return false;
    if(!VirtualAlloc((unsigned char*)column+p->committed,n,MEM_COMMIT,PAGE_READWRITE)) {
        account_arena(n,false);
        return false;
    }
    p->committed=end;
    p->charges++;
    return true;
}
void arena_free(Arena *a) {
    while(a->pages) {
        Pages *p=a->pages;
        a->pages=p->next;
        if(p->committed) {
            // Commit extensions may have been charged separately.
            account_arena(p->committed,false);
            for(size_t i=1;i<p->charges;i++) account_arena(0,false);
        }
        VirtualFree(p,0,MEM_RELEASE);
        account_arena(PAGE_BYTES,false);
    }
    if(a->data && VirtualFree(a->data,0,MEM_RELEASE)) account_arena(a->capacity,false);
    *a=(Arena){0};
}
