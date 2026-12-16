#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de.h"

bool arena_init(Arena *a,size_t n) {
    *a=(Arena){VirtualAlloc(NULL,n,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE),0,n};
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
    if(a->data) VirtualFree(a->data,0,MEM_RELEASE);
    *a=(Arena){0};
}

World *world_create(Arena *a) {
    World *w=TAKE(a,World,1);
    if(w) {
        *w=(World){0};
        for(unsigned i=0;i<CAPACITY;i++) w->next[i]=i+1;
    }
    return w;
}
Entity spawn(World *w,Vec3 p) {
    unsigned i=w->head;
    if(i==CAPACITY) return (Entity){CAPACITY,0};
    w->head=w->next[i];
    w->position[i]=p;
    w->mask[i]=POSITION;
    return (Entity){i,++w->generation[i]};
}
bool alive(const World *w,Entity e) {
    return e.id<CAPACITY && w->mask[e.id] && w->generation[e.id]==e.generation;
}
void despawn(World *w,Entity e) {
    if(!alive(w,e)) return;
    w->mask[e.id]=0;
    w->next[e.id]=w->head;
    w->head=e.id;
}

struct Jobs {
    HANDLE threads[16];
    SRWLOCK lock;
    CONDITION_VARIABLE start,done;
    unsigned workers,epoch,pending,count;
    volatile LONG cursor;
    bool stop;
    Task task;
    void *context;
};
static DWORD WINAPI worker(void *arg) {
    Jobs *j=arg;
    unsigned seen=0;
    AcquireSRWLockExclusive(&j->lock);
    for(;;) {
        while(!j->stop && seen==j->epoch)
            SleepConditionVariableSRW(&j->start,&j->lock,INFINITE,0);
        if(j->stop) break;
        seen=j->epoch;
        ReleaseSRWLockExclusive(&j->lock);
        for(;;) {
            unsigned i=(unsigned)InterlockedIncrement(&j->cursor)-1;
            if(i>=j->count) break;
            j->task(j->context,i);
        }
        AcquireSRWLockExclusive(&j->lock);
        if(!--j->pending) WakeConditionVariable(&j->done);
    }
    ReleaseSRWLockExclusive(&j->lock);
    return 0;
}
Jobs *jobs_create(Arena *a,unsigned n) {
    Jobs *j=TAKE(a,Jobs,1);
    if(!j) return NULL;
    *j=(Jobs){0};
    while(j->workers<n && j->workers<16) {
        HANDLE h=CreateThread(NULL,0,worker,j,0,NULL);
        if(!h) break;
        j->threads[j->workers++]=h;
    }
    return j;
}
// One producer. The caller owns context until all workers finish.
void jobs_run(Jobs *j,Task task,void *context,unsigned count) {
    if(!j || !j->workers) {
        for(unsigned i=0;i<count;i++) task(context,i);
        return;
    }
    AcquireSRWLockExclusive(&j->lock);
    j->context=context;
    j->task=task;
    j->cursor=0;
    j->count=count;
    j->pending=j->workers;
    ++j->epoch;
    WakeAllConditionVariable(&j->start);
    while(j->pending) SleepConditionVariableSRW(&j->done,&j->lock,INFINITE,0);
    ReleaseSRWLockExclusive(&j->lock);
}
void jobs_stop(Jobs *j) {
    if(!j) return;
    AcquireSRWLockExclusive(&j->lock);
    j->stop=true;
    WakeAllConditionVariable(&j->start);
    ReleaseSRWLockExclusive(&j->lock);
    for(unsigned i=0;i<j->workers;i++) {
        WaitForSingleObject(j->threads[i],INFINITE);
        CloseHandle(j->threads[i]);
    }
}
