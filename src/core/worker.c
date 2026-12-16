#include "pool.h"

_Static_assert(ATOMIC_INT_LOCK_FREE==2,"Expected lock-free Win64 counters");

// Immutable end during a dispatch. Claim each index once, including stolen work.
static _Thread_local Arena *current;
Arena *job_scratch(void) { return current; }

static void drain(Lane *self,Lane *queue) {
    Jobs *j=self->owner;
    unsigned i=atomic_load_explicit(&queue->next,memory_order_relaxed);
    while(i<queue->end) {
        if(!atomic_compare_exchange_weak_explicit(&queue->next,&i,i+1,
            memory_order_relaxed,memory_order_relaxed)) continue;
        self->stolen+=queue!=self;
        current->used=0;
        j->task(j->context,i);
        i=atomic_load_explicit(&queue->next,memory_order_relaxed);
    }
}
DWORD WINAPI worker(void *arg) {
    Lane *lane=arg;
    Jobs *j=lane->owner;
    current=&lane->scratch;
    unsigned seen=0;
    AcquireSRWLockExclusive(&j->lock);
    for(;;) {
        while(!j->stop && seen==j->epoch)
            SleepConditionVariableSRW(&j->start,&j->lock,INFINITE,0);
        if(j->stop) break;
        seen=j->epoch;
        ReleaseSRWLockExclusive(&j->lock);
        lane->stolen=0;
        for(unsigned n=0;n<j->workers;n++)
            drain(lane,&j->lanes[(lane->id+n)%j->workers]);
        AcquireSRWLockExclusive(&j->lock);
        if(!--j->pending) WakeConditionVariable(&j->done);
    }
    ReleaseSRWLockExclusive(&j->lock);
    return 0;
}
