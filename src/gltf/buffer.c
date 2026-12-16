#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincrypt.h>
#include <stdio.h>
#include "document.h"

Buffer read_buffer(Arena *a,const wchar_t *path,Json *uri) {
    wchar_t file[MAX_PATH];
    if(uri) {
        if(uri->type!='"' || uri->length<3) return (Buffer){0};
        const char *s=uri->start+1;
        unsigned n=uri->length-2;
        if(n>5 && !memcmp(s,"data:",5)) {
            const char *p=memchr(s,',',n);
            if(!p || p-s<7 || memcmp(p-7,";base64",7)) return (Buffer){0};
            DWORD size=n-(DWORD)(p+1-s);
            BYTE *data=TAKE(a,BYTE,size);
            if(!data || !CryptStringToBinaryA(p+1,size,CRYPT_STRING_BASE64,data,&size,NULL,NULL))
                return (Buffer){0};
            return (Buffer){data,size};
        }
        if(!path || wcslen(path)>=MAX_PATH || n>=MAX_PATH || *s=='/' || memchr(s,':',n) ||
           memchr(s,'\\',n)) return (Buffer){0};
        wcscpy(file,path);
        wchar_t *leaf=file;
        for(wchar_t *p=file;*p;p++) if(*p=='\\' || *p=='/') leaf=p+1;
        int len=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,n,leaf,MAX_PATH-1-(int)(leaf-file));
        if(!len || leaf-file+len>=MAX_PATH) return (Buffer){0};
        leaf[len]=0;
        path=file;
    }
    Buffer b={0};
    FILE *f=_wfopen(path,L"rb");
    if(!f) return b;
    long len=fseek(f,0,SEEK_END)?-1:ftell(f);
    rewind(f);
    unsigned char *data=len>0?arena_take(a,len,4):NULL;
    if(data && fread(data,len,1,f)==1) b=(Buffer){data,(unsigned)len};
    fclose(f);
    return b;
}
