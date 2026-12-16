#pragma once
#include "arena.h"

typedef struct Archive Archive;
bool archive_pack(const wchar_t *output,wchar_t **inputs,unsigned count);
const Archive *archive_open(const wchar_t *path);
const void *archive_find(const Archive *,const wchar_t *name,size_t *size);
void archive_close(const Archive *);

bool archive_pack_compressed(const wchar_t *output,wchar_t **inputs,unsigned count);
// Raw members borrow the mapping. Compressed members borrow scratch storage.
const void *archive_extract(const Archive *,const wchar_t *,Arena *scratch,size_t *size);

// Members keep paths relative to root. Mount once before starting workers.
bool archive_project(const wchar_t *output,const wchar_t *root,wchar_t **inputs,unsigned count);
bool project_mount(const wchar_t *file);
bool project_mounted(void);
void project_unmount(void);
