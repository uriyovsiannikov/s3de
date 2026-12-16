#pragma once
#include "container.h"
#include "s3de/archive.h"
#include <wchar.h>

enum { S3_PAK=4 };
typedef struct { wchar_t name[124]; uint32_t offset,size; } Entry;
struct Archive { Header header; Entry entries[]; };
_Static_assert(sizeof(Entry)==256,"Archive entry");

const Entry *archive_entry(const Archive *,const wchar_t *);
bool archive_compress(Entry *,unsigned,unsigned char *,unsigned *);
