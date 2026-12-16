#include "../../src/scene/legacy.h"
#include <string.h>
bool legacy_fixture(const wchar_t *file,const Document *d) {
    static Legacy old;
    memcpy(&old,d,offsetof(Legacy,items));
    for(unsigned i=0;i<OLD_SLOTS;i++) {
        Object o=d->items[i];
        if(o.parent==NO_ID) o.parent=OLD_SLOTS;
        memcpy(old.items[i],&o,OLD_SIZE);
    }
    return save_write(file,0x53335002,&old,offsetof(Legacy,prefab));
}
