#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/catalog.h"
#include <stdio.h>
#include <wchar.h>

// Stable IDs are kept in the source recipe so clean builds agree.
static AssetId id(unsigned key) {
    AssetId value={{0x3e,0x24,0x51,0x08,0x51,0x61,0x45,0x4c,
                    0x90,0x91,0x18,0x2d,0x41,0x94,0x71,(uint8_t)key}};
    return value;
}
static bool build(Arena *a) {
    const wchar_t *path=L"out/assets/demo.s3db";
    AssetCatalog *old=catalog_open(a,path);
    AssetCatalog *c=catalog_create(a,16,24);
    if(!c) return false;
    unsigned pack=catalog_add(c,id(10),COOK_INPUT,L"src/assets/pack.c",L"");
    unsigned rig=catalog_add(c,id(11),COOK_INPUT,L"src/animation/pack.c",L"");
    unsigned layout=catalog_add(c,id(12),COOK_INPUT,L"src/animation/disk.h",L"");
    unsigned codec=catalog_add(c,id(13),COOK_INPUT,L"src/io/compress.c",L"");
    unsigned bundle=catalog_add(c,id(14),COOK_INPUT,L"src/io/bundle.c",L"");
    unsigned mesh=catalog_add(c,id(1),COOK_MESH,L"assets/lantern.obj",L"out/assets/lantern.s3mesh");
    unsigned tile=catalog_add(c,id(2),COOK_TEXTURE,L"assets/paving.bmp",L"out/assets/paving.s3tex");
    unsigned moth=catalog_add(c,id(3),COOK_RIG,L"assets/moth.gltf",L"out/assets/moth.s3rig");
    unsigned pak=catalog_add(c,id(4),COOK_ARCHIVE,L"",L"out/assets/demo.s3pak");
    if(!catalog_depends(c,mesh,pack) || !catalog_depends(c,tile,pack) ||
       !catalog_depends(c,moth,rig) || !catalog_depends(c,moth,layout) ||
       !catalog_depends(c,pak,codec) || !catalog_depends(c,pak,bundle) ||
       !catalog_depends(c,pak,mesh) || !catalog_depends(c,pak,tile) ||
       !catalog_depends(c,pak,moth)) return false;
    unsigned rebuilt;
    if(!catalog_build(c,old,a,&rebuilt)) return false;
    if(rebuilt && !catalog_save(c,path)) return false;
    if(rebuilt) printf("Rebuilt %u products\n",rebuilt);
    return true;
}
bool cook_pine(void);
int wmain(int argc,wchar_t **argv) {
    if(!cook_pine()) return 1;
    bool watch=argc==2 && !wcscmp(argv[1],L"--watch");
    Arena a;
    if(!arena_init(&a,128*1024*1024)) return 1;
    bool ok;
    do {
        a.used=0;
        ok=build(&a);
        if(!ok) fputs("Content build failed\n",stderr);
        if(watch) Sleep(500);
    } while(watch);
    arena_free(&a);
    return ok?0:1;
}
