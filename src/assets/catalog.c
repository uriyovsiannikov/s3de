#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include "catalog.h"

AssetId asset_uuid(void) {
    GUID g;
    AssetId id={0};
    if(SUCCEEDED(CoCreateGuid(&g))) memcpy(&id,&g,sizeof(id));
    return id;
}
AssetCatalog *catalog_create(Arena *a,unsigned capacity,unsigned edges) {
    if(!a || !capacity || capacity>UINT32_MAX/sizeof(AssetRecord) ||
       edges>UINT32_MAX/sizeof(Dependency)) return NULL;
    AssetCatalog *c=TAKE(a,AssetCatalog,1);
    if(!c) return NULL;
    *c=(AssetCatalog){.capacity=capacity,.edge_capacity=edges};
    c->records=TAKE(a,AssetRecord,capacity);
    c->edges=TAKE(a,Dependency,edges);
    return c->records && c->edges?c:NULL;
}
const AssetRecord *catalog_find(const AssetCatalog *c,AssetId id) {
    if(c) for(unsigned i=0;i<c->count;i++)
        if(!memcmp(&c->records[i].id,&id,sizeof(id))) return c->records+i;
    return NULL;
}
unsigned catalog_add(AssetCatalog *c,AssetId id,AssetRecipe type,const wchar_t *src,const wchar_t *out) {
    AssetId zero={0};
    if(!c || c->count==c->capacity || !memcmp(&id,&zero,sizeof(id)) || catalog_find(c,id) ||
       (unsigned)type>COOK_INPUT || !src || !out || wcslen(src)>=260 || wcslen(out)>=260 ||
       (!*src && type!=COOK_ARCHIVE) || (!*out && type!=COOK_INPUT)) return UINT32_MAX;
    for(unsigned i=0;i<c->count;i++)
        if(*out && !_wcsicmp(c->records[i].output,out)) return UINT32_MAX;
    AssetRecord *r=c->records+c->count;
    memset(r,0,sizeof(*r));
    r->id=id;
    r->recipe=type;
    wcscpy(r->source,src);
    wcscpy(r->output,out);
    return c->count++;
}
bool catalog_depends(AssetCatalog *c,unsigned asset,unsigned dependency) {
    // Registration order is a topological ordering.
    if(!c || asset>=c->count || dependency>=asset || c->links==c->edge_capacity) return false;
    for(unsigned i=0;i<c->links;i++)
        if(c->edges[i].node==asset && c->edges[i].dependency==dependency) return false;
    c->edges[c->links++]=(Dependency){asset,dependency};
    return true;
}
Resource catalog_acquire(const AssetCatalog *c,Resources *manager,AssetId id,const wchar_t *archive) {
    const AssetRecord *r=catalog_find(c,id);
    if(!r || r->recipe>COOK_TEXTURE) return NO_RESOURCE;
    const wchar_t *name=r->output;
    for(const wchar_t *p=name;*p;p++) if(*p=='/' || *p=='\\') name=p+1;
    return resource_acquire(manager,r->recipe==COOK_TEXTURE?ASSET_TEXTURE:ASSET_MESH,
                            archive?archive:r->output,archive?name:NULL);
}
