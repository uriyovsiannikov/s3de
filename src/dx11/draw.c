#include "internal.h"

void renderer_gpu_culling(Renderer *r,bool enabled) { r->cull.enabled=enabled; }

static void indirect(Renderer *r,unsigned count,unsigned indices) {
    Culling *c=&r->cull;
    unsigned args[]={indices,0,0,0,0};
    CTX(UpdateSubresource,(ID3D11Resource*)c->args,0,NULL,args,0,0);
    CTX(CSSetConstantBuffers,0,1,&r->frame);
    CTX(CSSetConstantBuffers,1,1,&r->batch);
    CTX(CSSetShaderResources,0,1,&r->objects);
    ID3D11UnorderedAccessView *uav[]={c->counts,c->output};
    CTX(CSSetUnorderedAccessViews,1,2,uav,NULL);
    CTX(CSSetShader,c->filter,NULL,0);
    unsigned groups=(count+63)/64;
    CTX(Dispatch,groups>32768?32768:groups,(groups+32767)/32768,1);
    uav[0]=uav[1]=NULL;
    CTX(CSSetUnorderedAccessViews,1,2,uav,NULL);
    CTX(VSSetShaderResources,9,1,&c->visible);
    CTX(DrawIndexedInstancedIndirect,c->args,0);
    ID3D11ShaderResourceView *none=NULL;
    CTX(VSSetShaderResources,9,1,&none);
    r->stats.indirect++;
}
void draw_batches(Renderer *r,bool shadows) {
    bool gpu=r->cull.enabled && !shadows;
    CTX(VSSetConstantBuffers,1,1,&r->batch);
    for(unsigned i=0;i<r->mesh_count;i++) {
        unsigned count=(shadows || gpu?r->end[i]:r->visible_end[i])-r->start[i];
        if(!count) continue;
        Mesh *mesh=&r->meshes[i];
        unsigned offset[4]={r->start[i],count,gpu,r->cull.occlusion};
        CTX(UpdateSubresource,(ID3D11Resource*)r->batch,0,NULL,offset,0,0);
        CTX(VSSetShaderResources,3,1,&mesh->vertices);
        CTX(IASetIndexBuffer,mesh->indices,DXGI_FORMAT_R32_UINT,0);
        r->stats.draws++;
        r->stats.triangles+=count*(mesh->count/3);
        if(gpu) indirect(r,count,mesh->count);
        else CTX(DrawIndexedInstanced,mesh->count,count,0,0,0);
    }
    population_draw(r,shadows);
}
