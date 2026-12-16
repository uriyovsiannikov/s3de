#include "bytecode.h"
#include <stdio.h>
#include <string.h>
bool script_refresh(Script *s,const wchar_t *path,unsigned *error) {
    if(error) *error=0;
    if(!s || !path) return false;
    FILE *file=_wfopen(path,L"rb");
    if(!file) return false;
    char data[32768];
    size_t n=fread(data,1,sizeof(data),file);
    bool valid=!ferror(file) && n<sizeof(data) && !memchr(data,0,n);
    fclose(file);
    if(!valid) return false;
    uint64_t hash=14695981039346656037ull;
    for(size_t i=0;i<n;i++) hash=(hash^(unsigned char)data[i])*1099511628211ull;
    if(hash && hash==s->digest) return true;
    data[n]=0;
    if(!script_compile(s,data,error)) return false;
    s->digest=hash;
    return true;
}
