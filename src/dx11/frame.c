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
    Frame f={.mode={r->mode,r->cull.enabled},.settings=r->settings,.view=r->view,.width=r->width,.height=r->height,.aspect=(float)r->width/r->height};
    for(unsigned k=0;k<w->groups.light_count && f.count<MAX_LIGHTS;k++) {
        unsigned i=w->groups.light_ids[k];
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
    timer_begin(r);
    shadow_pass(r);
    timer_mark(r,PASS_SHADOW);
    CTX(RSSetViewports,1,&vp);
    CTX(VSSetShader,r->vs,NULL,0);
    CTX(OMSetRenderTargets,0,NULL,r->z);
    CTX(ClearDepthStencilView,r->z,D3D11_CLEAR_DEPTH,1,0);
    draw_batches(r,false);
    CTX(OMSetRenderTargets,0,NULL,NULL);

    timer_mark(r,PASS_DEPTH);
    compute_lighting(r);
    timer_mark(r,PASS_LIGHTS);
    ID3D11ShaderResourceView *none=NULL;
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
    timer_mark(r,PASS_SHADING);
    post_finish(r);
    lines_draw(r);
    Timer *timer=&r->timer;
    Sample *record=timer->active;
    timer_mark(r,PASS_POST);
    double submitted=cpu_ms();
    r->stats.submit_ms=submitted-gathered;
    bool ok=!r->swap || SUCCEEDED(IDXGISwapChain_Present(r->swap,1,0));
    r->stats.present_ms=cpu_ms()-submitted;
    if(record) record->sample.stats=r->stats;
    return ok;
}
