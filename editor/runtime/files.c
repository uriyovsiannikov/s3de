#include "document.h"
#include <wchar.h>
#include <string.h>

bool file_join(wchar_t *out,const wchar_t *root,const wchar_t *file) {
    if(!root || !file || wcslen(root)+wcslen(file)+2>260) return false;
    swprintf(out,260,L"%ls\\%ls",root,file);
    return true;
}
bool file_root(wchar_t *out,const wchar_t *path) {
    const wchar_t *end=wcsrchr(path,L'\\');
    if(!end || end-path>=260) return false;
    wmemcpy(out,path,end-path);
    out[end-path]=0;
    return true;
}
enum { PROJECT_VERSION=0x53335003 };
bool stage_read(const wchar_t *file,Document *d) {
    Arena a;
    if(!arena_init(&a,sizeof(Document))) return false;
    Document *tmp=TAKE(&a,Document,1);
    memset(tmp,0,sizeof(*tmp));
    bool ok=save_read(file,PROJECT_VERSION,tmp,sizeof(*tmp)) ||
        save_read(file,PROJECT_VERSION-1,tmp,offsetof(Document,prefab));
    ok=ok && document_valid(tmp);
    if(ok) *d=*tmp;
    arena_free(&a);
    return ok;
}
bool stage_write(const wchar_t *file,const Document *d) {
    return document_valid(d) && save_write(file,PROJECT_VERSION,d,sizeof(*d));
}
