#include "internal.h"
#include "../effects/pool.h"
_Static_assert(sizeof(Spark)==32,"HLSL particle stride");

void sparks_destroy(Sparks *s) {
    DROP(s->vs); DROP(s->ps);
    DROP(s->depth); DROP(s->blend);
    DROP(s->srv); DROP(s->buffer);
}
static bool reserve(Renderer *r,unsigned n) {
    Sparks *s=&r->sparks;
    if(n<=s->capacity) return true;
    ID3D11Buffer *buffer=NULL;
    ID3D11ShaderResourceView *srv=NULL;
    D3D11_BLEND_DESC blend={0};
    blend.RenderTarget[0]=(D3D11_RENDER_TARGET_BLEND_DESC){
        TRUE,D3D11_BLEND_ONE,D3D11_BLEND_ONE,D3D11_BLEND_OP_ADD,
        D3D11_BLEND_ONE,D3D11_BLEND_ONE,D3D11_BLEND_OP_ADD,7};
    if(!s->blend) CHECK(DEV(CreateBlendState,&blend,&s->blend));
    D3D11_DEPTH_STENCIL_DESC depth={.DepthEnable=TRUE,.DepthFunc=D3D11_COMPARISON_LESS_EQUAL,
        .DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO};
    if(!s->depth) CHECK(DEV(CreateDepthStencilState,&depth,&s->depth));
    D3D11_BUFFER_DESC b={.ByteWidth=n*sizeof(Spark),.BindFlags=D3D11_BIND_SHADER_RESOURCE,
        .MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED,.StructureByteStride=sizeof(Spark)};
    CHECK(DEV(CreateBuffer,&b,NULL,&buffer));
    D3D11_SHADER_RESOURCE_VIEW_DESC view={.ViewDimension=D3D11_SRV_DIMENSION_BUFFER,.Buffer.NumElements=n};
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)buffer,&view,&srv));
    DROP(s->srv); DROP(s->buffer);
    s->buffer=buffer; s->srv=srv; s->capacity=n;
    return true;
fail:
    DROP(buffer); DROP(srv);
    return false;
}
bool particles_submit(Renderer *r,const Particles *p) {
    if(!r || !p) return false;
    r->sparks.count=0;
    if(!p->count) return true;
    if(!reserve(r,p->capacity)) return false;
    D3D11_BOX range={0,0,0,p->count*sizeof(Spark),1,1};
    CTX(UpdateSubresource,(ID3D11Resource*)r->sparks.buffer,0,&range,p->sparks,0,0);
    r->sparks.count=p->count;
    return true;
}
void sparks_draw(Renderer *r) {
    Sparks *s=&r->sparks;
    unsigned count=s->count;
    s->count=0;
    if(!count || r->mode) return;
    CTX(OMSetDepthStencilState,s->depth,0);
    CTX(OMSetBlendState,s->blend,NULL,UINT_MAX);
    CTX(VSSetShaderResources,12,1,&s->srv);
    CTX(VSSetShader,s->vs,NULL,0);
    CTX(PSSetShader,s->ps,NULL,0);
    CTX(DrawInstanced,6,count,0,0);
    ID3D11ShaderResourceView *none=NULL;
    CTX(VSSetShaderResources,12,1,&none);
    CTX(OMSetBlendState,NULL,NULL,UINT_MAX);
    CTX(OMSetDepthStencilState,NULL,0);
    r->stats.draws++;
    r->stats.triangles+=2*count;
}
