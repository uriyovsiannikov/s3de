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
void post_occlusion(Renderer *r) {
    if(r->settings.occlusion<=0) return;
    ID3D11ShaderResourceView *none=NULL;
    CTX(PSSetShaderResources,8,1,&none);
    fullscreen(r,r->post.occlusion,r->post.ao.rt,r->depth,(r->width+1)/2,(r->height+1)/2);
    CTX(PSSetShaderResources,8,1,&r->post.ao.srv);
    D3D11_VIEWPORT vp={0,0,(float)r->width,(float)r->height,0,1};
    CTX(RSSetViewports,1,&vp);
    CTX(VSSetShader,r->vs,NULL,0);
}
void post_finish(Renderer *r) {
    Post *p=&r->post;
    ID3D11ShaderResourceView *source=p->hdr.srv;
    if(r->scattering_layers && !r->mode) {
        CTX(OMSetRenderTargets,0,NULL,NULL);
        CTX(PSSetShaderResources,1,1,&r->depth);
        fullscreen(r,p->diffuse,p->skin.rt,source,r->width,r->height);
        source=p->skin.srv;
    }
    if(r->outdoors && !r->mode) {
        CTX(OMSetRenderTargets,0,NULL,NULL);
        CTX(PSSetShaderResources,1,1,&r->depth);
        ID3D11ShaderResourceView *none=NULL;
        if(r->env.fog>0) {
            fullscreen(r,p->volume,p->mist.rt,NULL,p->mist.width,p->mist.height);
            CTX(PSSetShaderResources,20,1,&p->mist.srv);
        }
        fullscreen(r,p->outdoor,p->scene.rt,source,r->width,r->height);
        CTX(PSSetShaderResources,20,1,&none);
        source=p->scene.srv;
        unsigned next=p->sequence++%2;
        if(r->env.taa) {
            CTX(PSSetShaderResources,18,1,&p->history[1-next].srv);
            fullscreen(r,p->resolve,p->history[next].rt,source,r->output_w,r->output_h);
            CTX(PSSetShaderResources,18,1,&none);
            source=p->history[next].srv;
        }
        if(r->env.auto_exposure) {
            CTX(PSSetShaderResources,19,1,&p->meter[1-next].srv);
            fullscreen(r,p->expose,p->meter[next].rt,source,1,1);
            CTX(PSSetShaderResources,19,1,&p->meter[next].srv);
        }
    }
    if(r->settings.bloom>0) {
        unsigned w=(r->width+3)/4,h=(r->height+3)/4;
        fullscreen(r,p->bright,p->glow.rt,source,w,h);
        fullscreen(r,p->blur_x,p->scratch.rt,p->glow.srv,w,h);
        fullscreen(r,p->blur_y,p->glow.rt,p->scratch.srv,w,h);
        CTX(PSSetShaderResources,7,1,&p->glow.srv);
    }
    CTX(PSSetShaderResources,1,1,&r->depth);
    CTX(PSSetShaderResources,10,1,&r->cull.z.all);
    fullscreen(r,p->tone,r->target,source,r->output_w,r->output_h);
    ID3D11ShaderResourceView *none=NULL;
    CTX(PSSetShaderResources,19,1,&none);
    CTX(PSSetShaderResources,7,1,&none);
    CTX(PSSetShaderResources,1,1,&none);
    CTX(PSSetShaderResources,10,1,&none);
}

void debug_view(Renderer *r,DebugView mode) {
    if((unsigned)mode<VIEW_COUNT) r->mode=mode;
}

void sky_draw(Renderer *r) {
    ID3D11ShaderResourceView *none=NULL;
    CTX(PSSetShaderResources,17,1,&none);
    if(!r->outdoors) return;
    Image *sky=&r->post.sky;
    fullscreen(r,r->post.atmosphere,sky->rt,NULL,sky->width,sky->height);
    CTX(GenerateMips,sky->srv);
    CTX(PSSetShaderResources,17,1,&sky->srv);
    D3D11_VIEWPORT vp={0,0,(float)r->width,(float)r->height,0,1};
    CTX(RSSetViewports,1,&vp);
    CTX(VSSetShader,r->vs,NULL,0);
}
