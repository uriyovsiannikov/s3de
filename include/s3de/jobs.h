#pragma once
#include "arena.h"

typedef struct Jobs Jobs;
typedef void (*Task)(void *context, unsigned index);
Jobs *jobs_create(Arena *, unsigned workers);
void jobs_run(Jobs *, Task, void *context, unsigned count);
void jobs_stop(Jobs *);
unsigned jobs_stolen(const Jobs *);
Arena *job_scratch(void);
