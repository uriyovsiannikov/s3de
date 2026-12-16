#include "internal.h"

unsigned texture_upload(Renderer *r,const uint32_t *rgba) {
    if(!rgba || r->layers>=MAX_TEXTURES) return MAX_TEXTURES;
    CTX(UpdateSubresource,(ID3D11Resource*)r->atlas,r->layers,NULL,rgba,TEX_SIZE*4,0);
    return r->layers++;
}
bool create_textures(Renderer *r) {
    D3D11_TEXTURE2D_DESC t={.Width=TEX_SIZE,.Height=TEX_SIZE,.MipLevels=1,.ArraySize=MAX_TEXTURES,
        .Format=DXGI_FORMAT_R8G8B8A8_UNORM,.SampleDesc.Count=1,.BindFlags=D3D11_BIND_SHADER_RESOURCE};
    CHECK(DEV(CreateTexture2D,&t,NULL,&r->atlas));
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)r->atlas,NULL,&r->textures));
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
