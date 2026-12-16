#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/arena.h"

void account_arena(size_t,bool);

bool arena_init(Arena *a,size_t n) {
    *a=(Arena){VirtualAlloc(NULL,n,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE),0,n};
    if(a->data) account_arena(n,true);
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
void arena_free(Arena *a) {
    if(a->data && VirtualFree(a->data,0,MEM_RELEASE)) account_arena(a->capacity,false);
    *a=(Arena){0};
}
