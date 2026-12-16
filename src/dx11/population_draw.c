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
void population_draw(Renderer *r,bool shadow) {
    for(unsigned i=0;i<POPULATIONS;i++) {
        Population *p=r->populations.slots+i;
        if(!p->count) continue;
        unsigned n=p->count*p->clusters;
        unsigned tasks=p->clusters<8?n:p->count*((p->clusters+7)/8);
        unsigned batch[]={p->clusters,tasks,population_stride(p),r->cull.occlusion};
        CTX(UpdateSubresource,(ID3D11Resource*)r->batch,0,NULL,batch,0,0);
        ID3D11ShaderResourceView *views[]={p->placements,p->bounds,p->vertices,p->visible};
        if(!shadow) {
            unsigned args[]={p->width,0,0,0};
            CTX(UpdateSubresource,(ID3D11Resource*)p->args,0,NULL,args,0,0);
            CTX(CSSetConstantBuffers,0,1,&r->frame);
            CTX(CSSetConstantBuffers,1,1,&r->batch);
            CTX(CSSetShaderResources,13,2,views);
            CTX(CSSetShader,r->populations.filter,NULL,0);
            ID3D11UnorderedAccessView *u[]={p->counts,p->output};
            CTX(CSSetUnorderedAccessViews,1,2,u,NULL);
            CTX(Dispatch,(tasks+63)/64,1,1);
            u[0]=u[1]=NULL;
            CTX(CSSetUnorderedAccessViews,1,2,u,NULL);
        }
        CTX(VSSetShader,shadow?r->populations.shadow:r->populations.vs,NULL,0);
        CTX(VSSetShaderResources,13,4,views);
        if(shadow) CTX(DrawInstanced,p->width,n,0,0);
        else { CTX(DrawInstancedIndirect,p->args,0); r->stats.indirect++; }
        memset(views,0,sizeof(views));
        CTX(VSSetShaderResources,13,4,views);
        CTX(CSSetShaderResources,13,2,views);
        r->stats.draws++;
        r->stats.triangles+=p->width/3*n;
    }
}
