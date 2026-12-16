#include "json.h"
#include <string.h>

typedef struct { const char *p,*end; Arena *arena; } Reader;
static char peek(Reader *r) {
    while(r->p<r->end && strchr(" \r\n\t",*r->p)) r->p++;
    return r->p<r->end?*r->p:0;
}
static Json *value(Reader *r,unsigned depth) {
    char c=peek(r);
    if(!c || depth>64) return NULL;
    Json *j=TAKE(r->arena,Json,1);
    if(!j) return NULL;
    j->type=c;
    j->start=r->p++;
    if(c=='[' || c=='{') {
        char end=c=='['?']':'}';
        if(peek(r)!=end) for(;;) {
            if(c=='{') {
                if(peek(r)!='"' || !value(r,depth+1) || peek(r)!=':') return NULL;
                r->p++;
            }
            if(!value(r,depth+1)) return NULL;
            if(peek(r)!=',') break;
            r->p++;
        }
        if(peek(r)!=end) return NULL;
        r->p++;
    } else if(c=='"') {
        while(r->p<r->end && *r->p!='"') {
            if(*r->p=='\\' && ++r->p==r->end) return NULL;
            r->p++;
        }
        if(r->p==r->end) return NULL;
        r->p++;
    } else {
        if(!strchr("-0123456789tfn",c)) return NULL;
        while(r->p<r->end && !strchr(",]} \t\r\n",*r->p)) r->p++;
    }
    j->length=(unsigned)(r->p-j->start);
    j->next=(Json*)(r->arena->data+r->arena->used);
    return j;
}
Json *parse_json(Arena *a,const char *s,size_t size) {
    Reader r={s,s+size,a};
    Json *root=value(&r,0);
    return root && root->type=='{' && !peek(&r)?root:NULL;
}
