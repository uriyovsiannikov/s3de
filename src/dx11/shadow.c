#include "internal.h"

bool create_shadow(Renderer *r) {
    ID3D11Texture2D *tex=NULL;
    D3D11_TEXTURE2D_DESC t={.Width=SHADOW_SIZE,.Height=SHADOW_SIZE,.MipLevels=1,.ArraySize=1,
        .Format=DXGI_FORMAT_R32_TYPELESS,.SampleDesc.Count=1,
        .BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE};
    CHECK(DEV(CreateTexture2D,&t,NULL,&tex));
    D3D11_DEPTH_STENCIL_VIEW_DESC ds={.Format=DXGI_FORMAT_D32_FLOAT,.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D};
    CHECK(DEV(CreateDepthStencilView,(ID3D11Resource*)tex,&ds,&r->shadow_depth));
    D3D11_SHADER_RESOURCE_VIEW_DESC sv={.Format=DXGI_FORMAT_R32_FLOAT,
        .ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D,.Texture2D.MipLevels=1};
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
