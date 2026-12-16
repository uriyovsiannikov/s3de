#include "internal.h"

#define CMD(name,...) c->lpVtbl->name(c,__VA_ARGS__)
static void record(Renderer *r,ID3D11DeviceContext *c,unsigned slice) {
    D3D11_VIEWPORT vp={0,0,SHADOW_SIZE,SHADOW_SIZE,0,1};
    CMD(RSSetViewports,1,&vp);
    CMD(IASetPrimitiveTopology,D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    CMD(VSSetConstantBuffers,0,1,&r->frame);
    CMD(VSSetConstantBuffers,1,1,&r->batch);
    CMD(VSSetShaderResources,0,1,&r->objects);
    CMD(VSSetShader,r->shadow_vs,NULL,0);
    CMD(OMSetRenderTargets,0,NULL,r->shadow_depth[slice]);
    CMD(ClearDepthStencilView,r->shadow_depth[slice],D3D11_CLEAR_DEPTH,1,0);
    for(unsigned i=0;i<r->mesh_count;i++) {
        unsigned count=r->end[i]-r->start[i];
        if(!count) continue;
        Mesh *mesh=r->meshes+i;
        unsigned data[]={r->start[i],count,0,slice};
        CMD(UpdateSubresource,(ID3D11Resource*)r->batch,0,NULL,data,0,0);
        CMD(VSSetShaderResources,3,1,&mesh->vertices);
        CMD(IASetIndexBuffer,mesh->indices,DXGI_FORMAT_R32_UINT,0);
        CMD(DrawIndexedInstanced,mesh->count,count,0,0,0);
    }
    for(unsigned i=0;i<POPULATIONS;i++) {
        Population *p=r->populations.slots+i;
        if(!p->count) continue;
        unsigned data[]={p->clusters,p->count*p->clusters,population_stride(p),slice};
        CMD(UpdateSubresource,(ID3D11Resource*)r->batch,0,NULL,data,0,0);
        CMD(VSSetShader,r->populations.shadow,NULL,0);
        CMD(VSSetShaderResources,13,1,&p->placements);
        CMD(VSSetShaderResources,14,1,&p->bounds);
        CMD(VSSetShaderResources,15,1,&p->vertices);
        CMD(DrawInstanced,p->width,data[1],0,0);
    }
    CMD(OMSetRenderTargets,0,NULL,NULL);
}
static void worker_record(void *context,unsigned i) {
    Renderer *r=context;
    ID3D11DeviceContext *c=r->deferred[i];
    record(r,c,i);
    CMD(FinishCommandList,FALSE,r->commands+i);
}
void draw_cascades(Renderer *r) {
    unsigned n=r->outdoors?3:1;
    bool parallel=n>1 && r->jobs;
    for(unsigned i=0;parallel && i<n;i++)
        if(!r->deferred[i] && FAILED(DEV(CreateDeferredContext,0,r->deferred+i))) parallel=false;
    if(parallel) jobs_run(r->jobs,worker_record,r,n);
    for(unsigned i=0;i<n;i++) {
        if(r->commands[i]) {
            CTX(ExecuteCommandList,r->commands[i],TRUE);
            DROP(r->commands[i]);
        } else record(r,r->c,i);
    }
    for(unsigned i=0;i<r->mesh_count;i++) if(r->end[i]>r->start[i]) {
        r->stats.draws+=n;
        r->stats.triangles+=n*(r->end[i]-r->start[i])*(r->meshes[i].count/3);
    }
    for(unsigned i=0;i<POPULATIONS;i++) {
        Population *p=r->populations.slots+i;
        if(!p->count) continue;
        r->stats.draws+=n;
        r->stats.triangles+=n*p->count*p->clusters*(p->width/3);
    }
}
