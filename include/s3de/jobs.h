#pragma once
#include "arena.h"

typedef struct Jobs Jobs;
typedef void (*Task)(void *context, unsigned index);
Jobs *jobs_create(Arena *, unsigned workers);
void jobs_run(Jobs *, Task, void *context, unsigned count);
void jobs_stop(Jobs *);
unsigned jobs_stolen(const Jobs *);
Arena *job_scratch(void);

typedef struct TaskGraph TaskGraph;
TaskGraph *tasks_create(Arena *,unsigned nodes,unsigned edges);
// Build and run from one producer. UINT32_MAX means insertion failed.
unsigned tasks_add(TaskGraph *,Task,void *context,unsigned index);
bool tasks_after(TaskGraph *,unsigned node,unsigned prerequisite);
bool tasks_run(TaskGraph *,Jobs *);

// Attach caller-owned trace storage between dispatches. Pass NULL to detach.
// The owner reads spans only after jobs_run returns.
typedef struct {
    uint64_t start,end;
    unsigned dispatch,index,lane,queue;
} JobSpan;
typedef struct {
    JobSpan *spans;
    unsigned capacity,count,dropped;
    uint64_t frequency,origin;
} JobTrace;
bool jobs_trace(Jobs *,JobTrace *,JobSpan *storage,unsigned capacity);
