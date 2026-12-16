#include "internal.h"

static bool resize_atlas(Renderer *r,unsigned n) {
    ID3D11Texture2D *atlas=NULL;
    ID3D11ShaderResourceView *view=NULL;
    D3D11_TEXTURE2D_DESC t={.Width=TEX_SIZE,.Height=TEX_SIZE,.MipLevels=ATLAS_MIPS,.ArraySize=n,
        .Format=DXGI_FORMAT_R8G8B8A8_UNORM,.SampleDesc.Count=1,.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET,.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS};
    if(!r->mip_source) {
        t.ArraySize=1;
        CHECK(DEV(CreateTexture2D,&t,NULL,&r->mip_source));
        CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)r->mip_source,NULL,&r->mip_view));
        t.ArraySize=n;
    }
    t.MiscFlags=0;
    CHECK(DEV(CreateTexture2D,&t,NULL,&atlas));
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)atlas,NULL,&view));
    for(unsigned i=0;i<r->layers*ATLAS_MIPS;i++)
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
bool generate_layer(Renderer *r,unsigned id) {
    CTX(GenerateMips,r->mip_view);
    for(unsigned i=0;i<ATLAS_MIPS;i++)
        CTX(CopySubresourceRegion,(ID3D11Resource*)r->atlas,id*ATLAS_MIPS+i,0,0,0,
            (ID3D11Resource*)r->mip_source,i,NULL);
    return true;
}
bool texture_replace(Renderer *r,unsigned id,const uint32_t *pixels) {
    CTX(UpdateSubresource,(ID3D11Resource*)r->mip_source,0,NULL,pixels,TEX_SIZE*4,0);
    return generate_layer(r,id);
}
unsigned texture_upload(Renderer *r,const uint32_t *rgba) {
    if(!rgba) return MAX_TEXTURES;
    unsigned id=texture_reserve(r);
    if(id==MAX_TEXTURES || !texture_replace(r,id,rgba)) return MAX_TEXTURES;
    r->occupied[id]=true;
    if(id==r->layers) r->layers++;
    return id;
}
unsigned texture_reserve(Renderer *r) {
    unsigned id=0;
    while(id<r->layers && r->occupied[id]) id++;
    if(id>=MAX_TEXTURES) return MAX_TEXTURES;
    if(id==r->allocated_layers && !resize_atlas(r,id?2*id:4)) return MAX_TEXTURES;
    return id;
}
bool create_textures(Renderer *r) {
    D3D11_SAMPLER_DESC s={.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR,.MaxLOD=12,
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

bool texture_orm(Renderer *r,unsigned layer,unsigned map) {
    if(!r || !layer || layer>=r->layers || map>=r->layers ||
       !r->occupied[layer] || !r->occupied[map]) return false;
    r->orm[layer]=map;
    return true;
}

bool texture_copy(Renderer *r,unsigned dst,unsigned src) {
    if(!r || !dst || dst==src || dst>=r->layers || src>=r->layers ||
       !r->occupied[dst] || !r->occupied[src]) return false;
    for(unsigned i=0;i<ATLAS_MIPS;i++)
        CTX(CopySubresourceRegion,(ID3D11Resource*)r->atlas,dst*ATLAS_MIPS+i,0,0,0,
            (ID3D11Resource*)r->atlas,src*ATLAS_MIPS+i,NULL);
    return true;
}
