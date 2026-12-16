#pragma once
#include "arena.h"

typedef struct Archive Archive;
bool archive_pack(const wchar_t *output,wchar_t **inputs,unsigned count);
const Archive *archive_open(const wchar_t *path);
const void *archive_find(const Archive *,const wchar_t *name,size_t *size);
void archive_close(const Archive *);
