#pragma once
#include "container.h"
const void *project_member(const wchar_t *,size_t *);
bool project_borrowed(const void *);
bool project_range(const wchar_t **,uint64_t *,unsigned);
