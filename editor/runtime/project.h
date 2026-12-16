#pragma once
#include "document.h"
enum { MAPS=128 };
typedef struct {
    unsigned count,startup;
    wchar_t maps[MAPS][80];
} Project;
bool project_dirs(const wchar_t *);
bool manifest_read(const wchar_t *,Project *);
bool manifest_write(const wchar_t *,const Project *);
bool map_path(wchar_t *,const wchar_t *,const wchar_t *);
bool open_document(const wchar_t *,Project *,unsigned *,Document *);
const wchar_t *resource_dir(const wchar_t *);
bool resource_path(wchar_t *,const wchar_t *,const wchar_t *);
bool resource_target(wchar_t *,const wchar_t *,const wchar_t *);
