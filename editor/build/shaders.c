#include "../../src/dx11/cache.h"
#include "../../src/io/container.h"
#include "s3de/document.h"
#include "s3de/saves.h"

bool bake_shaders(const wchar_t *root) {
    static const struct { const char *entry,*profile; } list[]={
#define SHADER(name,stage,slot) {#name,#stage "_5_0"},
#include "../../src/dx11/programs.inc"
#undef SHADER
    };
    wchar_t file[260],path[260];
    unsigned digest=shader_digest(path);
    if(!digest || !file_join(file,root,L"Shaders.s3index") ||
       !save_write(file,1,&digest,sizeof(digest))) return false;
    for(unsigned i=0;i<sizeof(list)/sizeof(*list);i++) {
        const char *entry=list[i].entry,*profile=list[i].profile;
        const void *mapped=NULL;
        ID3DBlob *code=NULL;
        wchar_t name[48];
        swprintf(name,48,L"%hs.s3c",entry);
        if(!file_join(file,root,name) || !bytecode(path,entry,profile,digest,&code,&mapped)) return false;
        const Header *h=mapped;
        Block data=h?(Block){h+1,h->bytes}:
            (Block){ID3D10Blob_GetBufferPointer(code),(unsigned)ID3D10Blob_GetBufferSize(code)};
        unsigned key=hash_block(digest,(Block){profile,strlen(profile)});
        key=hash_block(key,(Block){entry,strlen(entry)});
        bool ok=write_binary(file,5,key,0,data,(Block){0});
        close_binary(h);
        DROP(code);
        if(!ok) return false;
    }
    return true;
}
