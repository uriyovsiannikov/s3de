#include "obj.h"
#include <stdlib.h>
#include <errno.h>

const char *skip_space(const char *s) {
    while(*s==' ' || *s=='\t' || *s=='\r') s++;
    return s;
}
static bool boundary(char c) {
    return !c || c==' ' || c=='\t' || c=='\r' || c=='#';
}
bool read_attribute(const char *s,Vec3 *v,unsigned components) {
    float a[3]={0};
    for(unsigned i=0;i<components;i++) {
        char *end;
        s=skip_space(s);
        a[i]=strtof(s,&end);
        if(end==s || !boundary(*end) || !isfinite(a[i])) return false;
        s=end;
    }
    *v=(Vec3){a[0],a[1],a[2]};
    return true;
}
// OBJ uses one-based indices. Preserve zero for missing attributes.
static bool index_of(const char **s,unsigned count,unsigned *result) {
    if(boundary(**s)) return false;
    char *end;
    errno=0;
    long id=strtol(*s,&end,10);
    if(errno==ERANGE || !id || id>(long)count || id<-(long)count) return false;
    *result=id<0?(unsigned)((long)count+id+1):(unsigned)id;
    *s=end;
    return true;
}
bool read_corner(const char **line,Corner count,Corner *out) {
    const char *s=skip_space(*line);
    *out=(Corner){0};
    if(!index_of(&s,count.p,&out->p)) return false;
    if(*s=='/') {
        s++;
        if(*s!='/' && !index_of(&s,count.t,&out->t)) return false;
        if(*s=='/') {
            s++;
            if(!index_of(&s,count.n,&out->n)) return false;
        }
    }
    *line=skip_space(s);
    return boundary(*s);
}
