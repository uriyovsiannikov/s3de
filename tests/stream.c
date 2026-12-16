#include "../src/resources/internal.h"
#include "effects.h"
#include "../src/assets/dds.h"

void test_stream(Renderer *r,World *w) {
    unsigned data[41]={0x20534444,124,0,4,4};
    data[19]=32; data[20]=4; data[21]=0x30315844; data[33]=3; data[35]=1;
    unsigned formats[]={71,74,77,80,83,95,98};
    for(unsigned i=0;i<7;i++) {
        data[32]=formats[i];
        Dds view;
        assert(!dds_view(data,149,&view) && dds_view(data,sizeof(data),&view));
        unsigned id=dds_upload(r,&view,0);
        assert(id<MAX_TEXTURES);
        release_slot(r,false,id);
    }
    data[32]=71; data[37]=0x0000f800;
    data[7]=2; data[39]=0x000007e0;
    FILE *f=fopen("out/red.dds","wb");
    assert(f && fwrite(data,sizeof(data),1,f) && !fclose(f));
    Resources *m=resources_create(r,4,65536);
    assert(m && resources_budget(m,LAYER_BYTES));
    Resource h=resource_acquire(m,ASSET_TEXTURE,L"out/red.dds",NULL);
    assert(resources_wait(m,h,5000) && resources_resident(m)==LAYER_BYTES);
    assert(resource_revision(m,h)==1 && resources_pump(m,false)==false && resource_revision(m,h)==2);
    world_reset(w);
    unsigned id=block(w,(Vec3){0,0,4},(Vec3){1,1,1});
    unsigned layer=resource_slot(m,h);
    w->material[id]=(Material){layer,1,0};
    uint32_t zero[TEX_SIZE*TEX_SIZE]={0};
    unsigned orm=texture_upload(r,zero);
    RenderSettings s=render_defaults();
    unsigned base=red_pixel(r,w,(Camera){0},s);
    assert(texture_orm(r,layer,orm));
    unsigned dark=red_pixel(r,w,(Camera){0},s);
    assert(base>dark+20);
    release_slot(r,false,orm);
    Resource other=resource_acquire(m,ASSET_TEXTURE,L"out/assets/paving.s3tex",NULL);
    assert(!resources_wait(m,other,5000) && resource_state(m,h)==ASSET_READY);
    resource_release(m,other);
    resource_release(m,h);
    Resource cached=resource_acquire(m,ASSET_TEXTURE,L"out/red.dds",NULL);
    assert(resource_state(m,cached)==ASSET_READY && resource_state(m,h)==ASSET_INVALID);
    resource_release(m,cached);
    other=resource_acquire(m,ASSET_TEXTURE,L"out/assets/paving.s3tex",NULL);
    assert(resources_wait(m,other,5000) && resource_slot(m,other)==layer);
    m->ceiling=LAYER_BYTES*2;
    budget_apply(m,(VideoMemory){8*LAYER_BYTES,9*LAYER_BYTES});
    assert(!resources_limit(m) && !make_room(m,1));
    assert(resource_state(m,other)==ASSET_READY && resources_resident(m)==LAYER_BYTES);
    resource_release(m,other);
    assert(!resources_resident(m));
    budget_apply(m,(VideoMemory){8*LAYER_BYTES,2*LAYER_BYTES});
    assert(resources_limit(m)==2*LAYER_BYTES && make_room(m,LAYER_BYTES));
    assert(resources_budget(m,0) && !m->ceiling && !resources_resident(m) && !resources_destroy(m));
    world_reset(w);
    puts("BC1-7, ORM, deferred texture load and budget eviction OK");
}
