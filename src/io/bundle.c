#include "archive.h"
#include <stdio.h>

static bool pack(const wchar_t *output,wchar_t **inputs,unsigned count,bool compress,const wchar_t *root) {
    if(!count || count>65536 || !inputs) return false;
    Arena table,data={0};
    unsigned bytes=count*sizeof(Entry);
    if(!arena_init(&table,bytes)) return false;
    Entry *entries=TAKE(&table,Entry,count);
    bool ok=false;
    size_t total=bytes;
    for(unsigned i=0;i<count;i++) {
        const wchar_t *name=inputs[i];
        if(root) {
            size_t n=wcslen(root);
            if(!n || _wcsnicmp(root,name,n) || name[n]!=L'\\') goto done;
            name+=n+1;
        } else for(const wchar_t *p=name;*p;p++) if(*p=='\\' || *p=='/') name=p+1;
        if(!*name || wcslen(name)>=(compress?123u:124u)) goto done;
        for(unsigned j=0;j<i;j++) if(!_wcsicmp(name,entries[j].name)) goto done;
        wcscpy(entries[i].name,name);
        FILE *f=_wfopen(inputs[i],L"rb");
        if(!f) goto done;
        long long n=_fseeki64(f,0,SEEK_END)?-1:_ftelli64(f);
        fclose(f);
        if(n<=0 || n>UINT32_MAX || total+n+3>UINT32_MAX) goto done;
        entries[i].offset=(unsigned)total;
        entries[i].size=(unsigned)n;
        total+=(n+3)&~3ll;
    }
    if(!arena_init(&data,total-bytes)) goto done;
    for(unsigned i=0;i<count;i++) {
        FILE *f=_wfopen(inputs[i],L"rb");
        if(!f) goto done;
        void *dest=data.data+(entries[i].offset-bytes);
        bool read=fread(dest,entries[i].size,1,f)==1 && fgetc(f)==EOF && !ferror(f);
        fclose(f);
        if(!read) goto done;
    }
    unsigned length=(unsigned)(total-bytes);
    if(compress && !archive_compress(entries,count,data.data,&length)) goto done;
    ok=write_binary(output,S3_PAK,count,compress,(Block){entries,bytes},(Block){data.data,length});
done:
    arena_free(&data);
    arena_free(&table);
    return ok;
}

bool archive_pack(const wchar_t *output,wchar_t **inputs,unsigned count) {
    return pack(output,inputs,count,false,NULL);
}
bool archive_pack_compressed(const wchar_t *output,wchar_t **inputs,unsigned count) {
    return pack(output,inputs,count,true,NULL);
}

bool archive_project(const wchar_t *output,const wchar_t *root,wchar_t **inputs,unsigned count) {
    return root && pack(output,inputs,count,false,root);
}
