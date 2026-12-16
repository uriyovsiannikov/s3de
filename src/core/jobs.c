#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/jobs.h"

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
