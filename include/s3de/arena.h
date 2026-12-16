#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct { unsigned char *data; size_t used, capacity; struct Pages *pages; } Arena;
bool arena_init(Arena *, size_t bytes);
void *arena_take(Arena *, size_t bytes, size_t alignment);
void arena_free(Arena *);
#define TAKE(a,T,n) ((T*)arena_take(a,sizeof(T)*(size_t)(n),_Alignof(T)))

typedef struct { size_t live,bytes,peak; } ArenaStats;
ArenaStats arena_stats(void);
bool arena_check(void);

bool arena_budget(size_t bytes);
void *arena_column(Arena *,size_t reserve);
bool column_commit(void *,size_t bytes);
