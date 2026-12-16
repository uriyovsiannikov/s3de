#include "internal.h"

static void fullscreen(Renderer *r,ID3D11PixelShader *shader,ID3D11RenderTargetView *target,
                       ID3D11ShaderResourceView *source,unsigned w,unsigned h) {
    D3D11_VIEWPORT vp={0,0,(float)w,(float)h,0,1};
    CTX(RSSetViewports,1,&vp);
    CTX(OMSetDepthStencilState,NULL,0);
    CTX(OMSetRenderTargets,1,&target,NULL);
    CTX(VSSetShader,r->post.fullscreen,NULL,0);
    CTX(PSSetConstantBuffers,0,1,&r->frame);
    CTX(PSSetSamplers,2,1,&r->post.clamp);
    CTX(PSSetShaderResources,6,1,&source);
    CTX(PSSetShader,shader,NULL,0);
    CTX(Draw,3,0);
    ID3D11ShaderResourceView *none=NULL;
    CTX(PSSetShaderResources,6,1,&none);
    CTX(OMSetRenderTargets,0,NULL,NULL);
    r->stats.post_draws++;
}
void post_finish(Renderer *r) {
    Post *p=&r->post;
    fullscreen(r,p->tone,r->target,p->hdr.srv,r->width,r->height);
}
