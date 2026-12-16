#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct { unsigned char *data; size_t used, capacity; } Arena;
bool arena_init(Arena *, size_t bytes);
void *arena_take(Arena *, size_t bytes, size_t alignment);
void arena_free(Arena *);
#define TAKE(a,T,n) ((T*)arena_take(a,sizeof(T)*(size_t)(n),_Alignof(T)))
