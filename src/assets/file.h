#pragma once
#include "s3de/arena.h"

// Returns a mutable, NUL-terminated text buffer. Embedded NUL is invalid.
char *read_text(Arena *scratch,const wchar_t *path);
