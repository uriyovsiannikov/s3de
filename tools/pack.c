#include "s3de/archive.h"
#include "s3de/animation.h"
#include "s3de/binary.h"
#include <stdio.h>
#include <wchar.h>

int wmain(int argc,wchar_t **argv) {
    if(argc==4 && !wcscmp(argv[1],L"rig")) {
        Arena scratch;
        if(!arena_init(&scratch,128*1024*1024)) return 1;
        bool converted=animation_pack(&scratch,argv[2],0,argv[3]);
        arena_free(&scratch);
        return converted?0:1;
    }
    if(argc>=4 && !wcscmp(argv[1],L"pakz")) return archive_pack_compressed(argv[2],argv+3,argc-3);
    if(argc>=4 && !wcscmp(argv[1],L"pak")) return archive_pack(argv[2],argv+3,argc-3)?0:1;
    if(argc!=4 || (wcscmp(argv[1],L"mesh") && wcscmp(argv[1],L"texture"))) {
        fputs("Usage: s3pack mesh|texture|rig source output\n",stderr);
        return 2;
    }
    bool ok;
    if(!wcscmp(argv[1],L"mesh")) {
        Arena scratch;
        if(!arena_init(&scratch,64*1024*1024)) return 1;
        ok=pack_mesh(&scratch,argv[2],argv[3]);
        arena_free(&scratch);
    } else ok=pack_texture(argv[2],argv[3]);
    if(!ok) fwprintf(stderr,L"Cannot convert %ls to %ls\n",argv[2],argv[3]);
    return ok?0:1;
}
