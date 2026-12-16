#include "cache.h"
#include "../io/container.h"
#include "internal.h"

typedef struct {
    const char *entry;
    ID3D11VertexShader **vs;
    ID3D11PixelShader **ps;
    ID3D11ComputeShader **cs;
} Program;

static bool compile(Renderer *r,const WCHAR *path,Program p,unsigned hash) {
    const char *profile=p.vs?"vs_5_0":p.cs?"cs_5_0":"ps_5_0";
    ID3DBlob *code=NULL;
    const void *mapped=NULL;
    if(!bytecode(path,p.entry,profile,hash,&code,&mapped)) return false;
    const Header *h=mapped;
    const void *bytes=h?(const void*)(h+1):ID3D10Blob_GetBufferPointer(code);
    SIZE_T size=h?h->bytes:ID3D10Blob_GetBufferSize(code);
    if(p.vs) CHECK(DEV(CreateVertexShader,bytes,size,NULL,p.vs));
    if(p.ps) CHECK(DEV(CreatePixelShader,bytes,size,NULL,p.ps));
    if(p.cs) CHECK(DEV(CreateComputeShader,bytes,size,NULL,p.cs));
    close_binary(h);
    DROP(code);
    return true;
fail:
    close_binary(h);
    DROP(code);
    return false;
}
bool shaders(Renderer *r) {
    WCHAR path[MAX_PATH];
    unsigned hash=shader_digest(path);
    if(!hash) return false;
    if(hash==r->shader_hash) return true;
    Program programs[]={
        {"vsMain",.vs=&r->vs},
        {"reduceCS",.cs=&r->cull.reduce},
        {"meshletCS",.cs=&r->populations.filter},
        {"patchVS",.vs=&r->populations.vs},
        {"patchShadow",.vs=&r->populations.shadow},
        {"filterCS",.cs=&r->cull.filter},
        {"skinCS",.cs=&r->skin},
        {"csMain",.cs=&r->cs},
        {"psMain",.ps=&r->ps},
        {"shadowMain",.vs=&r->shadow_vs},
        {"sparkVS",.vs=&r->sparks.vs},
        {"sparkPS",.ps=&r->sparks.ps},
        {"lineVS",.vs=&r->lines.vs},
        {"linePS",.ps=&r->lines.ps},
        {"fullVS",.vs=&r->post.fullscreen},
        {"aoPS",.ps=&r->post.occlusion},
        {"brightPS",.ps=&r->post.bright},
        {"blurX",.ps=&r->post.blur_x},
        {"blurY",.ps=&r->post.blur_y},
        {"decodeBC",.ps=&r->decode_bc},
        {"volumePS",.ps=&r->post.volume},
        {"outdoorPS",.ps=&r->post.outdoor},
        {"temporalPS",.ps=&r->post.resolve},
        {"exposurePS",.ps=&r->post.expose},
        {"skyPS",.ps=&r->post.atmosphere},
        {"tonePS",.ps=&r->post.tone},
    };
    enum { N=sizeof(programs)/sizeof(*programs) };
    IUnknown *old[N];
    void *slots[N];
    for(unsigned i=0;i<N;i++) {
        Program p=programs[i];
        slots[i]=p.vs?(void*)p.vs:p.cs?(void*)p.cs:(void*)p.ps;
        memcpy(&old[i],slots[i],sizeof(old[i]));
        memset(slots[i],0,sizeof(old[i]));
    }
    bool ok=true;
    for(unsigned i=0;i<N && ok;i++) ok=compile(r,path,programs[i],hash);
    for(unsigned i=0;i<N;i++) {
        IUnknown *drop=old[i];
        if(!ok) {
            memcpy(&drop,slots[i],sizeof(drop));
            memcpy(slots[i],&old[i],sizeof(old[i]));
        }
        DROP(drop);
    }
    if(ok) { r->shader_hash=hash; r->shadow_valid=false; }
    return ok;
}
bool renderer_reload_shaders(Renderer *r) { return shaders(r); }
