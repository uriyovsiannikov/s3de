#include "internal.h"

bool shaders(Renderer *r) {
    WCHAR path[MAX_PATH];
    DWORD len=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!len || len>=MAX_PATH) return false;
    WCHAR *name=wcsrchr(path,L'\\');
    if(!name || name-path+15>=MAX_PATH) return false;
    wcscpy(name+1,L"forward.hlsl");
    const char *entry[]={"vsMain","csMain","psMain","shadowMain","fullVS","tonePS"};
    const char *profile[]={"vs_5_0","cs_5_0","ps_5_0","vs_5_0","vs_5_0","ps_5_0"};
    ID3DBlob *code=NULL,*errors=NULL;
    for(int i=0;i<6;i++) {
        const D3D_SHADER_MACRO macros[]={{"COMPUTE",i==1?"1":"0"},{NULL,NULL}};
        HRESULT hr=D3DCompileFromFile(path,macros,D3D_COMPILE_STANDARD_FILE_INCLUDE,entry[i],profile[i],
            D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors);
        if(errors) fprintf(stderr,"%s\n",(char*)ID3D10Blob_GetBufferPointer(errors));
        DROP(errors);
        CHECK(hr);
        void *bytes=ID3D10Blob_GetBufferPointer(code);
        SIZE_T size=ID3D10Blob_GetBufferSize(code);
        if(i==0) CHECK(DEV(CreateVertexShader,bytes,size,NULL,&r->vs));
        if(i==1) CHECK(DEV(CreateComputeShader,bytes,size,NULL,&r->cs));
        if(i==3) CHECK(DEV(CreateVertexShader,bytes,size,NULL,&r->shadow_vs));
        if(i==4) CHECK(DEV(CreateVertexShader,bytes,size,NULL,&r->post.fullscreen));
        if(i==5) CHECK(DEV(CreatePixelShader,bytes,size,NULL,&r->post.tone));
        if(i==2) CHECK(DEV(CreatePixelShader,bytes,size,NULL,&r->ps));
        DROP(code);
    }
    return true;
fail:
    DROP(code);
    return false;
}
