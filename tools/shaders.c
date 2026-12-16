#include "../src/dx11/cache.h"
#include "../src/io/container.h"
int main(void) {
    static const struct { const char *entry,*profile; } list[]={
#define SHADER(name,stage,slot) {#name,#stage "_5_0"},
#include "../src/dx11/programs.inc"
#undef SHADER
    };
    WCHAR path[MAX_PATH];
    unsigned hash=shader_digest(path);
    if(!hash) return 1;
    unsigned compiled=0;
    for(unsigned i=0;i<sizeof(list)/sizeof(*list);i++) {
        ID3DBlob *code=NULL;
        const void *mapped=NULL;
        if(!bytecode(path,list[i].entry,list[i].profile,hash,&code,&mapped)) return 1;
        if(code) compiled++;
        DROP(code);
        close_binary(mapped);
    }
    if(compiled) printf("Compiled %u shaders\n",compiled);
    return 0;
}
