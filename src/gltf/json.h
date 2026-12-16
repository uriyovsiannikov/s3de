#pragma once
#include "s3de/arena.h"
typedef struct Json {
    const char *start;
    unsigned length;
    struct Json *next;
    char type;
} Json;
Json *parse_json(Arena *,const char *text,size_t size);
Json *field(Json *,const char *);
Json *element(Json *,unsigned);
bool matches(Json *,const char *);
unsigned number(Json *,unsigned fallback);
static inline Json *first(Json *j) {
    return j && j->type=='[' && j+1<j->next?j+1:NULL;
}
