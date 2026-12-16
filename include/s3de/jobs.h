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
