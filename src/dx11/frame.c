#include "internal.h"

enum { CHUNK=CAPACITY/16 };
static void gather(void *ctx,unsigned group) {
    Renderer *r=ctx;
    World *w=r->world;
    unsigned first=group*CHUNK,n=0;
    for(unsigned i=first;i<first+CHUNK;i++) {
        if(!(w->mask[i]&BOX)) continue;
        Box b=w->box[i];
        r->data[first+n++]=(Instance){w->position[i],b.yaw,b.size,0,b.color,0};
    }
    r->counts[group]=n;
}
bool render(Renderer *r,World *w,Jobs *jobs,Vec3 camera) {
    return render_camera(r,w,jobs,(Camera){.position=camera});
}
bool render_camera(Renderer *r,World *w,Jobs *jobs,Camera camera) {
    r->world=w;
    r->view=view_matrix(camera);
    jobs_run(jobs,gather,r,16);
    unsigned n=0;
    for(unsigned g=0;g<16;g++) {
        memmove(r->data+n,r->data+g*CHUNK,r->counts[g]*sizeof(Instance));
        n+=r->counts[g];
    }
    Frame f={.view=r->view,.width=r->width,.height=r->height,.aspect=(float)r->width/r->height};
    for(unsigned i=0;i<CAPACITY && f.count<MAX_LIGHTS;i++) {
        if(!(w->mask[i]&LIGHT)) continue;
        Light l=w->light[i];
        if(l.radius>0) f.lights[f.count++]=(Lamp){transform_point(&r->view,w->position[i]),l.radius,l.color,0};
    }
    CTX(UpdateSubresource,(ID3D11Resource*)r->frame,0,NULL,&f,0,0);
    D3D11_BOX range={0,0,0,n*sizeof(Instance),1,1};
    if(n) CTX(UpdateSubresource,(ID3D11Resource*)r->instances,0,&range,r->data,0,0);
    D3D11_VIEWPORT vp={0,0,f.width,f.height,0,1};
    CTX(RSSetViewports,1,&vp);
    CTX(IASetPrimitiveTopology,D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    CTX(VSSetConstantBuffers,0,1,&r->frame);
    CTX(VSSetShaderResources,0,1,&r->objects);
    CTX(VSSetShader,r->vs,NULL,0);
    CTX(PSSetShader,NULL,NULL,0);
    CTX(OMSetDepthStencilState,NULL,0);
    CTX(OMSetRenderTargets,0,NULL,r->z);
    CTX(ClearDepthStencilView,r->z,D3D11_CLEAR_DEPTH,1,0);
    CTX(DrawInstanced,36,n,0,0);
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

    const float sky[]={0.045f,0.065f,0.11f,1};
    CTX(ClearRenderTargetView,r->target,sky);
    CTX(OMSetRenderTargets,1,&r->target,r->z);
    CTX(OMSetDepthStencilState,r->equal,0);
    CTX(PSSetConstantBuffers,0,1,&r->frame);
    CTX(PSSetShaderResources,2,1,&r->mask);
    CTX(PSSetShader,r->ps,NULL,0);
    CTX(DrawInstanced,36,n,0,0);
    return !r->swap || SUCCEEDED(IDXGISwapChain_Present(r->swap,1,0));
}
