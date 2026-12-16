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

void shadow_pass(Renderer *r) {
    ID3D11ShaderResourceView *none=NULL;
    CTX(PSSetShaderResources,5,1,&none);
    D3D11_VIEWPORT vp={0,0,SHADOW_SIZE,SHADOW_SIZE,0,1};
    CTX(RSSetViewports,1,&vp);
    CTX(VSSetShader,r->shadow_vs,NULL,0);
    CTX(OMSetRenderTargets,0,NULL,r->shadow_depth);
    CTX(ClearDepthStencilView,r->shadow_depth,D3D11_CLEAR_DEPTH,1,0);
    draw_batches(r,true);
    CTX(OMSetRenderTargets,0,NULL,NULL);
    CTX(PSSetShaderResources,5,1,&r->shadow_map);
    CTX(PSSetSamplers,1,1,&r->compare);
}
