#include "s3de/document.h"
#include "s3de/saves.h"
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
#include "../io/container.h"
enum { SCENE_REVISION=0x53334301, PREFAB_TYPE=0x534650 };
bool legacy_read(const wchar_t *,Document *);
static unsigned kind(const wchar_t *path) {
    const wchar_t *ext=wcsrchr(path,L'.');
    return ext && !_wcsicmp(ext,L".s3prefab")?PREFAB_TYPE:S3_SCENE;
}
bool stage_read(const wchar_t *file,Document *d) {
    Arena a;
    if(!arena_init(&a,sizeof(Document))) return false;
    Document *tmp=TAKE(&a,Document,1);
    const Header *h=map_binary(file,kind(file));
    bool ok=false;
    if(h && h->extra==SCENE_REVISION) {
        if(h->count<=OBJECTS && h->bytes==offsetof(Document,items)+h->count*sizeof(Object)) {
            memcpy(tmp,h+1,h->bytes);
            ok=true;
        }
    } else ok=legacy_read(file,tmp);
    close_binary(h);
    ok=ok && document_valid(tmp);
    if(ok) memcpy(d,tmp,sizeof(*d));
    arena_free(&a);
    return ok;
}
bool stage_write(const wchar_t *file,const Document *d) {
    if(!document_valid(d)) return false;
    unsigned bytes=document_bytes(d);
    unsigned n=(bytes-offsetof(Document,items))/sizeof(Object);
    return write_binary(file,kind(file),n,SCENE_REVISION,(Block){d,bytes},(Block){0});
}
