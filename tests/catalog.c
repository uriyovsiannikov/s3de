#include "effects.h"
#include <windows.h>
#include <string.h>

static void revision(unsigned value) {
    FILE *f=fopen("out/recipe.dat","wb");
    assert(f && fwrite(&value,sizeof(value),1,f)==1 && !fclose(f));
}
void test_catalog(Renderer *r) {
    Arena a,small;
    assert(arena_init(&a,1024*1024) && arena_init(&small,64));
    AssetCatalog *c=catalog_create(&a,4,4);
    AssetId input=asset_uuid(),tile=asset_uuid(),pak=asset_uuid();
    unsigned i=catalog_add(c,input,COOK_INPUT,L"out/recipe.dat",L"");
    unsigned t=catalog_add(c,tile,COOK_TEXTURE,L"assets/paving.bmp",L"out/check.s3tex");
    unsigned p=catalog_add(c,pak,COOK_ARCHIVE,L"",L"out/check.s3pak");
    assert(i==0 && t==1 && p==2 && !catalog_depends(c,i,p));
    assert(catalog_depends(c,t,i) && catalog_depends(c,p,t) && !catalog_depends(c,p,t));
    assert(catalog_add(c,tile,COOK_INPUT,L"other",L"")==UINT32_MAX);
    revision(1);
    unsigned built;
    assert(catalog_build(c,NULL,&a,&built) && built==2);
    assert(catalog_save(c,L"out/check.s3db"));
    AssetCatalog *old=catalog_open(&a,L"out/check.s3db");
    assert(old && catalog_find(old,tile) && !catalog_find(old,asset_uuid()));
    assert(catalog_build(c,old,&a,&built) && built==0);
    const wchar_t *path=L"out/check.s3pak";
    const Archive *archive=archive_open(path);
    size_t size=0;
    assert(archive && !archive_find(archive,L"check.s3tex",&size));
    assert(!archive_extract(archive,L"check.s3tex",&small,&size) && !small.used);
    const void *bytes=archive_extract(archive,L"check.s3tex",&a,&size);
    assert(bytes && size==32+64*64*4);
    Resources *m=resources_create(r,4,65536);
    Resource h=catalog_acquire(old,m,tile,path);
    assert(resources_wait(m,h,5000));
    unsigned slot=resource_slot(m,h);
    Sleep(20);
    revision(2);
    assert(catalog_build(c,c,&a,&built) && built==2);
    for(unsigned n=0;n<2000 && resources_pump(m,true);n++) Sleep(1);
    assert(resource_revision(m,h)==2 && resource_slot(m,h)==slot);
    resource_release(m,h);
    assert(!resources_destroy(m));
    archive_close(archive);
    arena_free(&small);
    arena_free(&a);
    puts("Catalog UUID, dependency rebuild, XPRESS limits and live reload OK");
}
