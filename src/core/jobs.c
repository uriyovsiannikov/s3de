#include "pool.h"

Jobs *jobs_create(Arena *a,unsigned n) {
    Jobs *j=TAKE(a,Jobs,1);
    if(!j) return NULL;
    *j=(Jobs){0};
    while(j->workers<n && j->workers<16) {
        Lane *lane=&j->lanes[j->workers];
        if(!arena_init(&lane->scratch,32768)) break;
        lane->id=j->workers;
        lane->owner=j;
        HANDLE h=CreateThread(NULL,0,worker,lane,0,NULL);
        if(!h) { arena_free(&lane->scratch); break; }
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
    for(unsigned i=0;i<j->workers;i++) {
        unsigned begin=(uint64_t)i*count/j->workers;
        j->lanes[i].end=(uint64_t)(i+1)*count/j->workers;
        atomic_store(&j->lanes[i].next,begin);
    }
    j->pending=j->workers;
    ++j->epoch;
    WakeAllConditionVariable(&j->start);
    while(j->pending) SleepConditionVariableSRW(&j->done,&j->lock,INFINITE,0);
    if(j->trace) {
        JobTrace *trace=j->trace;
        unsigned base=trace->count,max=0;
        for(unsigned i=0;i<j->workers;i++) {
            trace->dropped+=j->lanes[i].dropped;
            if(j->lanes[i].recorded>max) max=j->lanes[i].recorded;
        }
        // Compact lane stripes in ascending address order after the barrier.
        for(unsigned row=0;row<max;row++) for(unsigned i=0;i<j->workers;i++) {
            if(row<j->lanes[i].recorded)
                trace->spans[trace->count++]=trace->spans[base+row*j->workers+i];
        }
    }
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
        arena_free(&j->lanes[i].scratch);
    }
}

unsigned jobs_stolen(const Jobs *j) {
    unsigned total=0;
    for(unsigned i=0;i<j->workers;i++) total+=j->lanes[i].stolen;
    return total;
}

bool jobs_trace(Jobs *j,JobTrace *trace,JobSpan *storage,unsigned capacity) {
    if(!j || (trace && (!storage || !capacity))) return false;
    if(trace) {
        LARGE_INTEGER hz,now;
        QueryPerformanceFrequency(&hz);
        QueryPerformanceCounter(&now);
        *trace=(JobTrace){.spans=storage,.capacity=capacity,.frequency=hz.QuadPart,.origin=now.QuadPart};
    }
    j->trace=trace;
    return true;
}
