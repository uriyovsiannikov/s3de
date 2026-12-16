#include "../../src/scene/legacy.h"
#include <string.h>
#include <wchar.h>
bool legacy_fixture(const wchar_t *file,const Document *d) {
    static Legacy old;
    memcpy(&old,d,offsetof(Legacy,items));
    for(unsigned i=0;i<OLD_SLOTS;i++) {
        Object o=d->items[i];
        if(o.parent==NO_ID) o.parent=OLD_SLOTS;
        memcpy(old.items[i],&o,OLD_SIZE);
    }
    Arena a;
    if(!arena_init(&a,sizeof(Document))) return false;
    Document *read=TAKE(&a,Document,1);
    wcscpy(old.prefab[2],L"Legacy.s3prefab");
    bool ok=save_write(file,0x53335003,&old,sizeof(old)) && stage_read(file,read) &&
        read->items[2].parent==NO_ID && !wcscmp(read->items[2].prefab,old.prefab[2]) &&
        save_write(file,0x53335002,&old,offsetof(Legacy,prefab));
    arena_free(&a);
    return ok;
}
