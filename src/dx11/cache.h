#pragma once
#include "internal.h"
unsigned shader_digest(WCHAR path[MAX_PATH]);
bool bytecode(const WCHAR *path,const char *entry,const char *profile,unsigned hash,ID3DBlob **,const void **out);
