#include "internal.h"
#include "../assets/dds.h"

unsigned dds_upload(Renderer *r,const Dds *d,unsigned slot) {
    unsigned id=slot?slot:texture_reserve(r);
    if(id>=MAX_TEXTURES) return MAX_TEXTURES;
    ID3D11Texture2D *source=NULL;
    ID3D11ShaderResourceView *view=NULL,*none=NULL;
    ID3D11RenderTargetView *target=NULL;
    D3D11_TEXTURE2D_DESC t={.Width=(d->width+3)&~3u,.Height=(d->height+3)&~3u,.MipLevels=1,.ArraySize=1,
        .Format=d->format,.SampleDesc.Count=1,.Usage=D3D11_USAGE_IMMUTABLE,.BindFlags=D3D11_BIND_SHADER_RESOURCE};
    D3D11_SUBRESOURCE_DATA data={d->pixels,d->pitch,0};
    CHECK(DEV(CreateTexture2D,&t,&data,&source));
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)source,NULL,&view));
    CHECK(DEV(CreateRenderTargetView,(ID3D11Resource*)r->mip_source,NULL,&target));
    D3D11_VIEWPORT vp={0,0,TEX_SIZE,TEX_SIZE,0,1};
    CTX(RSSetViewports,1,&vp);
    CTX(IASetPrimitiveTopology,D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    CTX(PSSetShaderResources,4,1,&none);
    CTX(OMSetRenderTargets,1,&target,NULL);
    CTX(VSSetShader,r->post.fullscreen,NULL,0);
    unsigned size[]={d->width,d->height,t.Width,t.Height};
    CTX(UpdateSubresource,(ID3D11Resource*)r->batch,0,NULL,size,0,0);
    CTX(PSSetConstantBuffers,1,1,&r->batch);
    CTX(PSSetShader,r->decode_bc,NULL,0);
    CTX(PSSetShaderResources,6,1,&view);
    CTX(PSSetSamplers,2,1,&r->post.clamp);
    CTX(Draw,3,0);
    CTX(OMSetRenderTargets,0,NULL,NULL);
    CTX(PSSetShaderResources,6,1,&none);
    DROP(target); DROP(view); DROP(source);
    if(!generate_layer(r,id)) return MAX_TEXTURES;
    r->occupied[id]=true;
    if(id==r->layers) r->layers++;
    return id;
fail:
    DROP(target); DROP(view); DROP(source);
    return MAX_TEXTURES;
}
