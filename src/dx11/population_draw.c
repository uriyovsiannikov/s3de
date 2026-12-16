#include "internal.h"

bool population_buffers(Renderer *r,Population *p) {
    ID3D11Buffer *ids=NULL;
    D3D11_BUFFER_DESC b={.ByteWidth=16,.BindFlags=D3D11_BIND_UNORDERED_ACCESS,
        .MiscFlags=D3D11_RESOURCE_MISC_DRAWINDIRECT_ARGS|D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS};
    CHECK(DEV(CreateBuffer,&b,NULL,&p->args));
    D3D11_UNORDERED_ACCESS_VIEW_DESC u={.ViewDimension=D3D11_UAV_DIMENSION_BUFFER,
        .Format=DXGI_FORMAT_R32_TYPELESS,.Buffer={0,4,D3D11_BUFFER_UAV_FLAG_RAW}};
    CHECK(DEV(CreateUnorderedAccessView,(ID3D11Resource*)p->args,&u,&p->counts));
    unsigned n=p->count*p->clusters;
    b.ByteWidth=n*4;
    b.BindFlags|=D3D11_BIND_SHADER_RESOURCE;
    b.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
    b.StructureByteStride=4;
    CHECK(DEV(CreateBuffer,&b,NULL,&ids));
    u.Format=DXGI_FORMAT_UNKNOWN;
    u.Buffer.NumElements=n;
    u.Buffer.Flags=0;
    CHECK(DEV(CreateUnorderedAccessView,(ID3D11Resource*)ids,&u,&p->output));
    D3D11_SHADER_RESOURCE_VIEW_DESC s={.ViewDimension=D3D11_SRV_DIMENSION_BUFFER,.Buffer.NumElements=n};
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)ids,&s,&p->visible));
    DROP(ids);
    return true;
fail:
    DROP(ids);
    return false;
}

// Deferred cascade command lists execute in order. Each pass finishes reading
// the compacted indices before the next dispatch reuses the same UAV.
#define CMD(name,...) c->lpVtbl->name(c,__VA_ARGS__)
void population_submit(Renderer *r,ID3D11DeviceContext *c,Population *p,bool shadow,unsigned slice) {
    unsigned n=p->count*p->clusters;
    unsigned tasks=p->clusters<8?n:p->count*((p->clusters+7)/8);
    bool indirect=!shadow || (r->outdoors && p->clusters>=8);
    unsigned flags=population_stride(p) | (shadow && indirect?0x40000000u:0);
    unsigned batch[]={p->clusters,tasks,flags,shadow?slice:r->cull.occlusion};
    CMD(UpdateSubresource,(ID3D11Resource*)r->batch,0,NULL,batch,0,0);
    ID3D11ShaderResourceView *views[]={p->placements,p->bounds,p->vertices,p->visible};
    if(indirect) {
        unsigned args[]={p->width,0,0,0};
        CMD(UpdateSubresource,(ID3D11Resource*)p->args,0,NULL,args,0,0);
        CMD(CSSetConstantBuffers,0,1,&r->frame);
        CMD(CSSetConstantBuffers,1,1,&r->batch);
        CMD(CSSetShaderResources,13,2,views);
        CMD(CSSetShader,r->populations.filter,NULL,0);
        ID3D11UnorderedAccessView *u[]={p->counts,p->output};
        CMD(CSSetUnorderedAccessViews,1,2,u,NULL);
        CMD(Dispatch,(tasks+63)/64,1,1);
        u[0]=u[1]=NULL;
        CMD(CSSetUnorderedAccessViews,1,2,u,NULL);
    }
    CMD(VSSetShader,shadow?r->populations.shadow:r->populations.vs,NULL,0);
    CMD(VSSetShaderResources,13,4,views);
    if(indirect) CMD(DrawInstancedIndirect,p->args,0);
    else CMD(DrawInstanced,p->width,n,0,0);
    memset(views,0,sizeof(views));
    CMD(VSSetShaderResources,13,4,views);
    CMD(CSSetShaderResources,13,2,views);
}
void population_draw(Renderer *r,bool shadow) {
    for(unsigned i=0;i<POPULATIONS;i++) {
        Population *p=r->populations.slots+i;
        if(!p->count) continue;
        population_submit(r,r->c,p,shadow,0);
        if(!shadow || (r->outdoors && p->clusters>=8)) r->stats.indirect++;
        r->stats.draws++;
        r->stats.triangles+=p->width/3*p->count*p->clusters;
    }
}
