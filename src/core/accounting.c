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
void account_arena(size_t bytes,bool allocate) {
    AcquireSRWLockExclusive(&lock);
    if(allocate) {
        if(!registered) registered=atexit(shutdown_report)==0;
        totals.live++;
        totals.bytes+=bytes;
        if(totals.bytes>totals.peak) totals.peak=totals.bytes;
    } else {
        totals.live--;
        totals.bytes-=bytes;
    }
    ReleaseSRWLockExclusive(&lock);
}
