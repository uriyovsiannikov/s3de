#include "internal.h"

static bool resize_atlas(Renderer *r,unsigned n) {
    ID3D11Texture2D *atlas=NULL;
    ID3D11ShaderResourceView *view=NULL;
    D3D11_TEXTURE2D_DESC t={.Width=TEX_SIZE,.Height=TEX_SIZE,.MipLevels=1,.ArraySize=n,
        .Format=DXGI_FORMAT_R8G8B8A8_UNORM,.SampleDesc.Count=1,.BindFlags=D3D11_BIND_SHADER_RESOURCE};
    CHECK(DEV(CreateTexture2D,&t,NULL,&atlas));
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)atlas,NULL,&view));
    for(unsigned i=0;i<r->layers;i++)
        CTX(CopySubresourceRegion,(ID3D11Resource*)atlas,i,0,0,0,(ID3D11Resource*)r->atlas,i,NULL);
    DROP(r->textures); DROP(r->atlas);
    r->atlas=atlas;
    r->textures=view;
    r->allocated_layers=n;
    return true;
fail:
    DROP(atlas);
    return false;
}
unsigned texture_upload(Renderer *r,const uint32_t *rgba) {
    unsigned id=0;
    while(id<r->layers && r->occupied[id]) id++;
    if(!rgba || id>=MAX_TEXTURES) return MAX_TEXTURES;
    if(id==r->allocated_layers && !resize_atlas(r,id?2*id:4)) return MAX_TEXTURES;
    CTX(UpdateSubresource,(ID3D11Resource*)r->atlas,id,NULL,rgba,TEX_SIZE*4,0);
    r->occupied[id]=true;
    if(id==r->layers) r->layers++;
    return id;
}
bool create_textures(Renderer *r) {
    D3D11_SAMPLER_DESC s={.Filter=D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT,
        .AddressU=D3D11_TEXTURE_ADDRESS_WRAP,.AddressV=D3D11_TEXTURE_ADDRESS_WRAP,
        .AddressW=D3D11_TEXTURE_ADDRESS_WRAP,.MaxAnisotropy=1,.ComparisonFunc=D3D11_COMPARISON_NEVER};
    CHECK(DEV(CreateSamplerState,&s,&r->wrap));
    uint32_t white[TEX_SIZE*TEX_SIZE];
    memset(white,255,sizeof(white));
    return texture_upload(r,white)==0;
fail:
    return false;
}

void trim_textures(Renderer *r) {
    if(r->allocated_layers<=4 || r->layers>r->allocated_layers/4) return;
    unsigned n=4;
    while(n<r->layers) n*=2;
    resize_atlas(r,n);
}
