#include "internal.h"

typedef struct {
    const char *entry;
    ID3D11VertexShader **vs;
    ID3D11PixelShader **ps;
    ID3D11ComputeShader **cs;
} Program;

static bool compile(Renderer *r,const WCHAR *path,Program p) {
    const char *profile=p.vs?"vs_5_0":p.cs?"cs_5_0":"ps_5_0";
    const D3D_SHADER_MACRO macros[]={{"COMPUTE",p.cs?"1":"0"},{NULL,NULL}};
    ID3DBlob *code=NULL,*errors=NULL;
    HRESULT hr=D3DCompileFromFile(path,macros,D3D_COMPILE_STANDARD_FILE_INCLUDE,p.entry,profile,
                                  D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors);
    if(errors) fprintf(stderr,"%s: %s\n",p.entry,(char*)ID3D10Blob_GetBufferPointer(errors));
    DROP(errors);
    CHECK(hr);
    void *bytes=ID3D10Blob_GetBufferPointer(code);
    SIZE_T size=ID3D10Blob_GetBufferSize(code);
    if(p.vs) CHECK(DEV(CreateVertexShader,bytes,size,NULL,p.vs));
    if(p.ps) CHECK(DEV(CreatePixelShader,bytes,size,NULL,p.ps));
    if(p.cs) CHECK(DEV(CreateComputeShader,bytes,size,NULL,p.cs));
    DROP(code);
    return true;
fail:
    DROP(code);
    return false;
}
bool shaders(Renderer *r) {
    WCHAR path[MAX_PATH];
    DWORD len=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!len || len>=MAX_PATH) return false;
    WCHAR *name=wcsrchr(path,L'\\');
    if(!name || name-path+15>=MAX_PATH) return false;
    wcscpy(name+1,L"forward.hlsl");
    Program programs[]={
        {"vsMain",.vs=&r->vs},
        {"csMain",.cs=&r->cs},
        {"psMain",.ps=&r->ps},
        {"shadowMain",.vs=&r->shadow_vs},
        {"fullVS",.vs=&r->post.fullscreen},
        {"aoPS",.ps=&r->post.occlusion},
        {"brightPS",.ps=&r->post.bright},
        {"blurX",.ps=&r->post.blur_x},
        {"blurY",.ps=&r->post.blur_y},
        {"tonePS",.ps=&r->post.tone},
    };
    for(unsigned i=0;i<sizeof(programs)/sizeof(*programs);i++)
        if(!compile(r,path,programs[i])) return false;
    return true;
}
