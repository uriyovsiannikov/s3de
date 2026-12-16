#pragma once
#include "arena.h"

typedef struct IoQueue IoQueue;
typedef struct { uint64_t id; unsigned bytes,error; } IoResult;
// Single producer and consumer. Keep buffers alive until completion or io_close.
// A zero ID means submission failed. Writes preserve bytes outside the range.
IoQueue *io_create(Arena *,unsigned capacity);
uint64_t io_read(IoQueue *,const wchar_t *,uint64_t offset,void *,unsigned bytes);
uint64_t io_write(IoQueue *,const wchar_t *,uint64_t offset,const void *,unsigned bytes);
bool io_cancel(IoQueue *,uint64_t id);
bool io_poll(IoQueue *,unsigned timeout_ms,IoResult *);
void io_close(IoQueue *);
