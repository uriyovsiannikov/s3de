#pragma once
#include "arena.h"

bool save_write(const wchar_t *path,unsigned version,const void *data,unsigned bytes);
bool save_read(const wchar_t *path,unsigned version,void *data,unsigned bytes);
