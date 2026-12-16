#include "catalog.h"
#include "s3de/archive.h"
#include "s3de/animation.h"
#include "s3de/binary.h"
#include <stdio.h>

static uint64_t mix(uint64_t h,const void *ptr,size_t bytes) {
    const unsigned char *p=ptr;
    while(bytes--) h=(h^*p++)*1099511628211ull;
    return h;
}
static bool digest(const wchar_t *path,uint64_t *value) {
    FILE *f=_wfopen(path,L"rb");
    if(!f) return false;
    unsigned char data[16384];
    size_t n;
    uint64_t h=14695981039346656037ull;
    while((n=fread(data,1,sizeof(data),f))) h=mix(h,data,n);
    bool ok=!ferror(f);
    fclose(f);
    *value=h;
    return ok;
}
static bool cook(AssetRecord *r,Arena *scratch,wchar_t **members,unsigned count) {
    switch(r->recipe) {
    case COOK_MESH: return pack_mesh(scratch,r->source,r->output);
    case COOK_TEXTURE: return pack_texture(r->source,r->output);
    case COOK_RIG: return animation_pack(scratch,r->source,0,r->output);
    case COOK_ARCHIVE: return archive_pack_compressed(r->output,members,count);
    default: return false;
    }
}
bool catalog_build(AssetCatalog *c,const AssetCatalog *previous,Arena *scratch,unsigned *rebuilt) {
    if(!c || !scratch || !rebuilt || !c->count) return false;
    *rebuilt=0;
    Arena temp=*scratch;
    wchar_t **members=TAKE(&temp,wchar_t*,c->count);
    if(!members) return false;
    for(unsigned i=0;i<c->count;i++) {
        AssetRecord *r=c->records+i;
        uint64_t h=14695981039346656037ull;
        if(*r->source && !digest(r->source,&h)) return false;
        h=mix(h,&r->recipe,sizeof(r->recipe));
        h=mix(h,r->source,wcslen(r->source)*sizeof(wchar_t));
        unsigned n=0;
        for(unsigned j=0;j<c->links;j++) if(c->edges[j].node==i) {
            AssetRecord *d=c->records+c->edges[j].dependency;
            h=mix(h,&d->id,sizeof(d->id));
            h=mix(h,&d->fingerprint,sizeof(d->fingerprint));
            h=mix(h,&d->product,sizeof(d->product));
            h=mix(h,d->output,wcslen(d->output)*sizeof(wchar_t));
            if(d->recipe!=COOK_INPUT) members[n++]=d->output;
        }
        const AssetRecord *old=catalog_find(previous,r->id);
        if(r->recipe==COOK_INPUT) { r->fingerprint=r->product=h; continue; }
        uint64_t product;
        if(!old || old->fingerprint!=h || wcscmp(old->output,r->output) ||
           !digest(r->output,&product) || product!=old->product) {
            if(!cook(r,&temp,members,n) || !digest(r->output,&product)) return false;
            (*rebuilt)++;
        }
        r->fingerprint=h;
        r->product=product;
    }
    return true;
}
