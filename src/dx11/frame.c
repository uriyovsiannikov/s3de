#include "internal.h"

bool render(Renderer *r,World *w,Jobs *jobs,Vec3 camera) {
    return render_camera(r,w,jobs,(Camera){.position=camera});
}
bool render_camera(Renderer *r,World *w,Jobs *jobs,Camera camera) {
    double start=cpu_ms();
    r->stats=(FrameStats){0};
    if(!update_transforms(w)) return false;
    r->world=w;
    r->view=view_matrix(camera);
    unsigned n=collect(r,jobs);
    Frame f={.settings=r->settings,.view=r->view,.width=r->width,.height=r->height,.aspect=(float)r->width/r->height};
    for(unsigned i=0;i<CAPACITY && f.count<MAX_LIGHTS;i++) {
        if(!(w->mask[i]&LIGHT)) continue;
        Light l=w->light[i];
        if(l.radius>0) f.lights[f.count++]=(Lamp){transform_point(&r->view,w->global[i].position),l.radius,l.color,0};
    }
    double gathered=cpu_ms();
    r->stats.gather_ms=gathered-start;
    r->stats.submitted=n;
    r->stats.lights=f.count;
    for(unsigned i=0;i<r->mesh_count;i++) r->stats.visible+=r->visible_end[i]-r->start[i];
    CTX(UpdateSubresource,(ID3D11Resource*)r->frame,0,NULL,&f,0,0);
    D3D11_BOX range={0,0,0,n*sizeof(Instance),1,1};
    if(n) CTX(UpdateSubresource,(ID3D11Resource*)r->instances,0,&range,r->data,0,0);
    D3D11_VIEWPORT vp={0,0,f.width,f.height,0,1};
    CTX(IASetPrimitiveTopology,D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    CTX(VSSetConstantBuffers,0,1,&r->frame);
    CTX(VSSetShaderResources,0,1,&r->objects);
    CTX(PSSetShader,NULL,NULL,0);
    CTX(OMSetDepthStencilState,NULL,0);
    r->cull.occlusion=false;
    shadow_pass(r);
    CTX(RSSetViewports,1,&vp);
    CTX(VSSetShader,r->vs,NULL,0);
    CTX(OMSetRenderTargets,0,NULL,r->z);
    CTX(ClearDepthStencilView,r->z,D3D11_CLEAR_DEPTH,1,0);
    draw_batches(r,false);
    CTX(OMSetRenderTargets,0,NULL,NULL);

    ID3D11ShaderResourceView *none=NULL;
    ID3D11UnorderedAccessView *off=NULL;
    CTX(PSSetShaderResources,2,1,&none);
    CTX(CSSetShader,r->cs,NULL,0);
    CTX(CSSetConstantBuffers,0,1,&r->frame);
    CTX(CSSetShaderResources,1,1,&r->depth);
    CTX(CSSetUnorderedAccessViews,0,1,&r->tiles,NULL);
    CTX(Dispatch,(r->width+15)/16,(r->height+15)/16,1);
    CTX(CSSetUnorderedAccessViews,0,1,&off,NULL);
    CTX(CSSetShaderResources,1,1,&none);

    if(r->cull.enabled) {
        hiz_build(r);
        r->cull.occlusion=true;
        CTX(CSSetShaderResources,10,1,&r->cull.z.all);
    }
    post_occlusion(r);
    const float sky[]={0.006f,0.012f,0.028f,1};
    CTX(ClearRenderTargetView,r->post.hdr.rt,sky);
    CTX(OMSetRenderTargets,1,&r->post.hdr.rt,r->z);
    CTX(OMSetDepthStencilState,r->equal,0);
    CTX(PSSetConstantBuffers,0,1,&r->frame);
    CTX(PSSetShaderResources,2,1,&r->mask);
    CTX(PSSetShaderResources,4,1,&r->textures);
    CTX(PSSetSamplers,0,1,&r->wrap);
    CTX(PSSetShader,r->ps,NULL,0);
    draw_batches(r,false);
    CTX(CSSetShaderResources,10,1,&none);
    post_finish(r);
    double submitted=cpu_ms();
    r->stats.submit_ms=submitted-gathered;
    bool ok=!r->swap || SUCCEEDED(IDXGISwapChain_Present(r->swap,1,0));
    r->stats.present_ms=cpu_ms()-submitted;
    return ok;
}
