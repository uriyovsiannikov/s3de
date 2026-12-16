#include "internal.h"

static void depth(Renderer *r) {
    D3D11_VIEWPORT vp={0,0,(float)r->width,(float)r->height,0,1};
    CTX(RSSetViewports,1,&vp);
    CTX(VSSetShader,r->vs,NULL,0);
    CTX(OMSetRenderTargets,0,NULL,r->z);
    CTX(ClearDepthStencilView,r->z,D3D11_CLEAR_DEPTH,1,0);
    draw_batches(r,false);
    CTX(OMSetRenderTargets,0,NULL,NULL);
}
static void shading(Renderer *r) {
    ID3D11ShaderResourceView *none=NULL;
    sky_draw(r);
    const float sky[]={0.006f,0.012f,0.028f,1};
    CTX(ClearRenderTargetView,r->post.hdr.rt,sky);
    CTX(OMSetRenderTargets,1,&r->post.hdr.rt,r->read_z);
    CTX(PSSetShaderResources,1,1,&r->depth);
    CTX(OMSetDepthStencilState,r->equal,0);
    CTX(PSSetConstantBuffers,0,1,&r->frame);
    CTX(PSSetShaderResources,2,1,&r->mask);
    CTX(PSSetShaderResources,23,1,&r->radiance);
    CTX(PSSetShaderResources,21,1,&r->details);
    CTX(PSSetShaderResources,22,1,&r->hd_maps);
    CTX(PSSetShaderResources,4,1,&r->textures);
    CTX(PSSetSamplers,0,1,&r->wrap);
    CTX(PSSetShader,(r->details || r->radiance)?r->ps_detail:r->ps,NULL,0);
    draw_batches(r,false);
    CTX(PSSetShaderResources,1,1,&none);
    sparks_draw(r);
    CTX(CSSetShaderResources,10,1,&none);
}
static void post(Renderer *r) {
    post_finish(r);
    lines_draw(r);
}
typedef struct { unsigned requires; void (*draw)(Renderer *); } Pass;
#define BIT(p) (1u<<(p))
static const Pass graph[PASS_COUNT]={
    [PASS_SHADOW]={0,shadow_pass},
    [PASS_DEPTH]={0,depth},
    [PASS_LIGHTS]={BIT(PASS_DEPTH),compute_lighting},
    [PASS_SHADING]={BIT(PASS_SHADOW)|BIT(PASS_DEPTH)|BIT(PASS_LIGHTS),shading},
    [PASS_POST]={BIT(PASS_SHADING),post}
};
bool graph_compile(Renderer *r) {
    unsigned done=0;
    for(unsigned i=0;i<PASS_COUNT;i++) {
        unsigned j=0;
        while(j<PASS_COUNT && ((done&BIT(j)) || (graph[j].requires&~done))) j++;
        if(j==PASS_COUNT || !graph[j].draw) return false;
        r->execution[i]=j;
        done|=BIT(j);
    }
    return true;
}
Sample *graph_execute(Renderer *r) {
    CTX(IASetPrimitiveTopology,D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    CTX(VSSetConstantBuffers,0,1,&r->frame);
    CTX(VSSetShaderResources,0,1,&r->objects);
    CTX(PSSetShader,NULL,NULL,0);
    CTX(OMSetDepthStencilState,NULL,0);
    r->cull.occlusion=false;
    timer_begin(r);
    Sample *record=r->timer.active;
    for(unsigned i=0;i<PASS_COUNT;i++) {
        graph[r->execution[i]].draw(r);
        timer_mark(r,i);
    }
    return record;
}
