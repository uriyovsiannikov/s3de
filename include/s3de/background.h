#pragma once
#include "jobs.h"

// One outstanding task per slot. Initialize with {0}. The owner must join
// before releasing the slot or the context. Poll also joins on success.
typedef struct { void *thread; Task task; void *context; } Background;
bool background_start(Background *,Task,void *);
bool background_poll(Background *);
void background_join(Background *);
