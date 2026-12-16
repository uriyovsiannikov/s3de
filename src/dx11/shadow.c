#include "internal.h"

bool create_shadow(Renderer *r) {
    ID3D11Texture2D *tex=NULL;
    D3D11_TEXTURE2D_DESC t={.Width=SHADOW_SIZE,.Height=SHADOW_SIZE,.MipLevels=1,.ArraySize=3,
        .Format=DXGI_FORMAT_R32_TYPELESS,.SampleDesc.Count=1,
        .BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE};
    CHECK(DEV(CreateTexture2D,&t,NULL,&tex));
    D3D11_DEPTH_STENCIL_VIEW_DESC ds={.Format=DXGI_FORMAT_D32_FLOAT,.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2DARRAY,
        .Texture2DArray.ArraySize=1};
    for(unsigned i=0;i<3;i++) {
        ds.Texture2DArray.FirstArraySlice=i;
        CHECK(DEV(CreateDepthStencilView,(ID3D11Resource*)tex,&ds,r->shadow_depth+i));
    }
    D3D11_SHADER_RESOURCE_VIEW_DESC sv={.Format=DXGI_FORMAT_R32_FLOAT,
        .ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY,.Texture2DArray={0,1,0,3}};
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)tex,&sv,&r->shadow_map));
    DROP(tex);
    D3D11_SAMPLER_DESC s={.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT,
        .AddressU=D3D11_TEXTURE_ADDRESS_CLAMP,.AddressV=D3D11_TEXTURE_ADDRESS_CLAMP,
        .AddressW=D3D11_TEXTURE_ADDRESS_CLAMP,.MaxAnisotropy=1,.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL};
    CHECK(DEV(CreateSamplerState,&s,&r->compare));
    return true;
fail:
    DROP(tex);
    return false;
}

static bool reusable(Renderer *r) {
    if(r->outdoors) { r->shadow_valid=false; return false; }
    for(unsigned i=0;i<POPULATIONS;i++) if(r->populations.slots[i].count) {
        r->shadow_valid=false;
        return false;
    }
    bool same=r->shadow_valid;
    for(unsigned i=0;i<16;i++) if(r->changed[i]) same=false;
    r->shadow_valid=true;
    return same;
}
void shadow_pass(Renderer *r) {
    ID3D11ShaderResourceView *none=NULL;
    CTX(PSSetShaderResources,5,1,&none);
    if(!reusable(r)) draw_cascades(r);
    CTX(PSSetShaderResources,5,1,&r->shadow_map);
    CTX(PSSetSamplers,1,1,&r->compare);
}
