#pragma once
#include "json.h"
#include "../assets/decode.h"
typedef struct { const unsigned char *data; unsigned size; } Buffer;
typedef struct { Json *root; Buffer *buffers; unsigned count; } Document;
bool document(Arena *,const wchar_t *,Document *);
Buffer read_buffer(Arena *,const wchar_t *,Json *);
static inline unsigned prop(Json *j,const char *s,unsigned fallback) {
    return number(field(j,s),fallback);
}
bool parse_document(Arena *,const wchar_t *,Buffer,Document *);
