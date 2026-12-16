#include "json.h"
#include <string.h>
bool matches(Json *j,const char *s) {
    return j && j->type=='"' && j->length==strlen(s)+2 && !memcmp(j->start+1,s,j->length-2);
}
Json *field(Json *j,const char *name) {
    if(j && j->type=='{')
        for(Json *k=j+1;k<j->next;k=k->next->next)
            if(matches(k,name)) return k->next;
    return NULL;
}
Json *element(Json *j,unsigned n) {
    for(Json *k=first(j);k && k<j->next;k=k->next)
        if(!n--) return k;
    return NULL;
}
unsigned number(Json *j,unsigned fallback) {
    if(!j) return fallback;
    uint64_t n=0;
    for(unsigned i=0;i<j->length;i++) {
        unsigned digit=j->start[i]-'0';
        if(digit>9 || (n=n*10+digit)>=UINT32_MAX) return UINT32_MAX;
    }
    return (unsigned)n;
}
