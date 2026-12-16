#include "catalog.h"

_Static_assert(sizeof(AssetRecord)==1080 && sizeof(Dependency)==8,"Catalog v1");
bool catalog_save(const AssetCatalog *c,const wchar_t *path) {
    return c && c->count && write_binary(path,S3_CATALOG,c->count,c->links,
        (Block){c->records,c->count*sizeof(AssetRecord)},(Block){c->edges,c->links*sizeof(Dependency)});
}
AssetCatalog *catalog_open(Arena *a,const wchar_t *path) {
    if(!a) return NULL;
    const Header *h=map_binary(path,S3_CATALOG);
    if(!h) return NULL;
    size_t mark=a->used;
    AssetCatalog *c=NULL;
    if(h->bytes!=h->count*sizeof(AssetRecord)+h->extra*sizeof(Dependency)) goto fail;
    c=catalog_create(a,h->count,h->extra);
    if(!c) goto fail;
    const AssetRecord *records=(const AssetRecord*)(h+1);
    for(unsigned i=0;i<h->count;i++) {
        const AssetRecord *r=records+i;
        if(r->source[259] || r->output[259] ||
           catalog_add(c,r->id,r->recipe,r->source,r->output)!=i) goto fail;
        c->records[i].fingerprint=r->fingerprint;
        c->records[i].product=r->product;
    }
    const Dependency *edges=(const Dependency*)(records+h->count);
    for(unsigned i=0;i<h->extra;i++)
        if(!catalog_depends(c,edges[i].node,edges[i].dependency)) goto fail;
    close_binary(h);
    return c;
fail:
    a->used=mark;
    close_binary(h);
    return NULL;
}
