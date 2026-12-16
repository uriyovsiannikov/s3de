#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/jobs.h"
#include <stdatomic.h>

typedef struct {
    Jobs *owner;
    unsigned id,end;
    atomic_uint next;
    unsigned stolen,recorded,dropped;
    Arena scratch;
    unsigned char padding[64];
} Lane;
struct Jobs {
    HANDLE threads[16];
    Lane lanes[16];
    SRWLOCK lock;
    CONDITION_VARIABLE start,done;
    unsigned workers,epoch,pending;
    bool stop;
    JobTrace *trace;
    Task task;
    void *context;
};
DWORD WINAPI worker(void *arg);
