#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "s3de/arena.h"

static SRWLOCK lock=SRWLOCK_INIT;
static ArenaStats totals;
static bool registered;

ArenaStats arena_stats(void) {
    AcquireSRWLockShared(&lock);
    ArenaStats s=totals;
    ReleaseSRWLockShared(&lock);
    return s;
}
bool arena_check(void) {
    ArenaStats s=arena_stats();
    if(!s.live) return true;
    char line[128];
    snprintf(line,sizeof(line),"S3DE: %zu unfreed arenas (%zu bytes)\n",s.live,s.bytes);
    OutputDebugStringA(line);
    fputs(line,stderr);
    return false;
}
static void shutdown_report(void) { arena_check(); }
static size_t limit;
bool arena_budget(size_t bytes) {
    AcquireSRWLockExclusive(&lock);
    bool ok=!bytes || totals.bytes<=bytes;
    if(ok) limit=bytes;
    ReleaseSRWLockExclusive(&lock);
    return ok;
}
bool account_memory(size_t bytes,bool allocate,bool owner) {
    AcquireSRWLockExclusive(&lock);
    if(allocate) {
        if(limit && bytes>limit-totals.bytes) { ReleaseSRWLockExclusive(&lock); return false; }
        if(!registered) registered=atexit(shutdown_report)==0;
        if(owner) totals.live++;
        totals.bytes+=bytes;
        if(totals.bytes>totals.peak) totals.peak=totals.bytes;
    } else {
        if(owner) totals.live--;
        totals.bytes-=bytes;
    }
    ReleaseSRWLockExclusive(&lock);
    return true;
}
