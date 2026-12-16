#include "document.h"
#include <string.h>

static unsigned word(const unsigned char *p) {
    unsigned v;
    memcpy(&v,p,4);
    return v;
}
bool document(Arena *a,const wchar_t *path,Document *d) {
    return parse_document(a,path,read_buffer(a,path,NULL),d);
}
bool parse_document(Arena *a,const wchar_t *path,Buffer file,Document *d) {
    Buffer bin={0};
    if(file.size<4) return false;
    const unsigned char *s=file.data;
    if(word(s)==0x46546c67) {
        if(file.size<28 || word(s+4)!=2 || word(s+8)!=file.size ||
           word(s+16)!=0x4e4f534a || word(s+12)>file.size-28) return false;
        unsigned n=word(s+12);
        const unsigned char *b=s+20+n;
        if(word(b+4)!=0x004e4942 || word(b)>file.size-28-n) return false;
        bin=(Buffer){b+8,word(b)};
        s+=20;
        file.size=n;
    }
    Json *root=parse_json(a,(const char*)s,file.size);
    if(!matches(field(field(root,"asset"),"version"),"2.0")) return false;
    Json *list=field(root,"buffers");
    unsigned n=0;
    for(Json *j=first(list);j && j<list->next;j=j->next) n++;
    *d=(Document){root,TAKE(a,Buffer,n),n};
    if(!n || !d->buffers) return false;
    unsigned i=0;
    for(Json *j=first(list);j<list->next;j=j->next,i++) {
        Json *uri=field(j,"uri");
        Buffer b=uri?read_buffer(a,path,uri):bin;
        unsigned length=prop(j,"byteLength",0);
        if(!length || length>b.size || (!uri && i)) return false;
        d->buffers[i]=(Buffer){b.data,length};
    }
    return true;
}
