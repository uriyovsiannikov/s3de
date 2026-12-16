#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de.h"
#undef NDEBUG
#include <assert.h>

void test_resources(Renderer *r) {
    Resources *m=resources_create(r,8,1024*1024);
    assert(m);
    const wchar_t *pak=L"out\\assets\\demo.s3pak";
    Resource a=resource_acquire(m,ASSET_MESH,pak,L"lantern.s3mesh");
    Resource b=resource_acquire(m,ASSET_MESH,pak,L"lantern.s3mesh");
    assert(a.id==b.id && resource_retain(m,b));
    resource_release(m,a);
    resource_release(m,b);
    assert(resources_wait(m,b,5000));
    unsigned slot=resource_slot(m,b);
    resource_release(m,b);
    Resource c=resource_acquire(m,ASSET_MESH,L"assets\\lantern.obj",NULL);
    assert(resource_state(m,b)==ASSET_INVALID && resources_wait(m,c,5000));
    assert(resource_slot(m,c)==slot);
    resource_release(m,c);
    Resource cancelled=resource_acquire(m,ASSET_TEXTURE,pak,L"missing");
    assert(resources_pump(m,false));
    resource_release(m,cancelled);
    Resource d=resource_acquire(m,ASSET_TEXTURE,pak,L"paving.s3tex");
    assert(resources_wait(m,d,5000));
    resource_release(m,d);
    const wchar_t *file=L"out\\reload.s3tex";
    assert(pack_texture(L"assets\\paving.bmp",file));
    Resource t=resource_acquire(m,ASSET_TEXTURE,file,NULL);
    assert(resources_wait(m,t,5000));
    unsigned layer=resource_slot(m,t);
    Sleep(20);
    assert(pack_texture(L"assets\\paving.bmp",file));
    for(unsigned n=0;n<2000 && resources_pump(m,true);n++) Sleep(1);
    assert(resource_revision(m,t)==2 && resource_slot(m,t)==layer);
    resource_release(m,t);
    assert(!resources_destroy(m));
}
