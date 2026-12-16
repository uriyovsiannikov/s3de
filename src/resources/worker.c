#include "internal.h"

static DWORD WINAPI loader(void *context) {
    Resources *r=context;
    while(WaitForSingleObject(r->wake,INFINITE)==WAIT_OBJECT_0) {
        if(InterlockedCompareExchange(&r->stop,0,0)) break;
        r->scratch.used=0;
        r->task.success=decode_task(&r->task,&r->scratch);
        SetEvent(r->done);
    }
    return 0;
}
Resources *resources_create(Renderer *renderer,unsigned capacity,size_t scratch_bytes) {
    Arena table;
    if(!renderer || !capacity || capacity>MAX_TEXTURES+MAX_MESHES ||
       !arena_init(&table,sizeof(Resources)+sizeof(Asset)*capacity+16)) return NULL;
    Resources *r=TAKE(&table,Resources,1);
    r->entries=TAKE(&table,Asset,capacity);
    r->capacity=capacity;
    r->renderer=renderer;
    r->table=table;
    if(!arena_init(&r->scratch,scratch_bytes)) goto fail;
    r->wake=CreateEventW(NULL,FALSE,FALSE,NULL);
    r->done=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!r->wake || !r->done) goto fail;
    r->worker=CreateThread(NULL,0,loader,r,0,NULL);
    if(r->worker) return r;
fail:
    resources_destroy(r);
    return NULL;
}
unsigned resources_destroy(Resources *r) {
    if(!r) return 0;
    if(r->worker) {
        InterlockedExchange(&r->stop,1);
        SetEvent(r->wake);
        WaitForSingleObject(r->worker,INFINITE);
        CloseHandle(r->worker);
    }
    if(r->wake) CloseHandle(r->wake);
    if(r->done) CloseHandle(r->done);
    finish_task(&r->task);
    unsigned leaked=0;
    for(unsigned i=0;i<r->capacity;i++) {
        Asset *a=&r->entries[i];
        if(a->refs || a->slot) {
            leaked+=a->refs;
            release_slot(r->renderer,a->type==ASSET_MESH,a->slot);
        }
    }
    if(leaked) fprintf(stderr,"S3DE: %u resource references still live\n",leaked);
    Arena table=r->table;
    arena_free(&r->scratch);
    arena_free(&table);
    return leaked;
}
