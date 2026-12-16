#include "internal.h"

Asset *lookup(Resources *r,Resource h) {
    if(!r || h.id>=r->capacity) return NULL;
    Asset *a=&r->entries[h.id];
    return a->refs && a->generation==h.generation?a:NULL;
}
Resource resource_acquire(Resources *r,AssetType type,const wchar_t *path,const wchar_t *member) {
    if(!r || !path || !*path || (type!=ASSET_MESH && type!=ASSET_TEXTURE)) return NO_RESOURCE;
    if(!member) member=L"";
    if(wcslen(member)>=124) return NO_RESOURCE;
    wchar_t full[MAX_PATH];
    DWORD n=GetFullPathNameW(path,MAX_PATH,full,NULL);
    if(!n || n>=MAX_PATH) return NO_RESOURCE;
    unsigned slot=r->capacity;
    for(unsigned i=0;i<r->capacity;i++) {
        Asset *a=&r->entries[i];
        if((a->refs || a->slot) && a->type==type && !_wcsicmp(a->path,full) && !_wcsicmp(a->member,member)) {
            if(!a->refs) {
                a->generation++;
                a->refs=1;
                return (Resource){i,a->generation};
            }
            Resource h={i,a->generation};
            return resource_retain(r,h)?h:NO_RESOURCE;
        }
        if(!a->refs && (slot==r->capacity || (r->entries[slot].slot &&
           (!a->slot || a->age<r->entries[slot].age)))) slot=i;
    }
    if(slot==r->capacity) return NO_RESOURCE;
    Asset *a=&r->entries[slot];
    evict(r,a);
    *a=(Asset){.refs=1,.generation=a->generation+1,.type=type,.pending=true};
    wcscpy(a->path,full);
    wcscpy(a->member,member);
    return (Resource){slot,a->generation};
}
bool resource_retain(Resources *r,Resource h) {
    Asset *a=lookup(r,h);
    if(!a || a->refs==UINT_MAX) return false;
    a->refs++;
    return true;
}
void resource_release(Resources *r,Resource h) {
    Asset *a=lookup(r,h);
    if(a && !--a->refs) {
        a->age=++r->clock;
        if(!r->budget || a->pending || (r->ceiling && r->resident>r->budget)) evict(r,a);
    }
}
AssetState resource_state(Resources *r,Resource h) {
    Asset *a=lookup(r,h);
    if(!a) return ASSET_INVALID;
    if(a->slot) return ASSET_READY;
    return a->failed?ASSET_FAILED:ASSET_LOADING;
}
unsigned resource_slot(Resources *r,Resource h) {
    Asset *a=lookup(r,h);
    return a?a->slot:0;
}
unsigned resource_revision(Resources *r,Resource h) {
    Asset *a=lookup(r,h);
    return a?a->revision:0;
}
