#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

static void drain(Resources *m) {
    for(unsigned n=0;n<2000;n++) {
        if(!resources_pump(m,true)) return;
        Sleep(1);
    }
    assert(0);
}
void test_reload(Renderer *r) {
    const wchar_t *path=L"out\\reload.s3mesh";
    AssetMemory before=renderer_memory(r);
    Resources *m=resources_create(r,4,65536);
    assert(m && CopyFileW(L"out\\assets\\lantern.s3mesh",path,FALSE));
    Resource h=resource_acquire(m,ASSET_MESH,path,NULL);
    assert(resources_wait(m,h,5000));
    unsigned id=resource_slot(m,h);
    size_t bytes=renderer_memory(r).mesh_bytes;
    Sleep(20);
    FILE *f=_wfopen(path,L"wb");
    assert(f && fputs("broken",f)>=0 && !fclose(f));
    drain(m);
    assert(resource_revision(m,h)==1 && resource_slot(m,h)==id);
    assert(renderer_memory(r).mesh_bytes==bytes);
    assert(CopyFileW(L"out\\triangle.s3mesh",path,FALSE));
    drain(m);
    assert(resource_revision(m,h)==2 && resource_slot(m,h)==id);
    assert(renderer_memory(r).mesh_bytes<bytes);
    resource_release(m,h);
    assert(resources_destroy(m)==0);
    assert(renderer_memory(r).mesh_bytes==before.mesh_bytes);
    puts("Mesh reload and rollback OK");
}
