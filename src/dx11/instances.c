#include "internal.h"

bool instances_reserve(Renderer *r,unsigned count) {
    if(count<=r->instance_capacity) return true;
    if(count>ECS_LIMIT) return false;
    unsigned n=ECS_CHUNK;
    while(n<count) n*=2;
    if(!column_commit(r->data,n*sizeof(Instance)) ||
       !column_commit(r->scratch,n*sizeof(Instance)) ||
       !column_commit(r->keys,n*sizeof(unsigned)) ||
       !column_commit(r->visible,n*sizeof(bool))) return false;

    ID3D11Buffer *instances=NULL,*indices=NULL;
    ID3D11ShaderResourceView *objects=NULL,*visible=NULL;
    ID3D11UnorderedAccessView *output=NULL;
    D3D11_BUFFER_DESC b={.ByteWidth=n*sizeof(Instance),.BindFlags=D3D11_BIND_SHADER_RESOURCE,
        .MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED,.StructureByteStride=sizeof(Instance)};
    D3D11_SHADER_RESOURCE_VIEW_DESC s={.ViewDimension=D3D11_SRV_DIMENSION_BUFFER,.Buffer.NumElements=n};
    CHECK(DEV(CreateBuffer,&b,NULL,&instances));
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)instances,&s,&objects));
    b.ByteWidth=n*4;
    b.BindFlags|=D3D11_BIND_UNORDERED_ACCESS;
    b.StructureByteStride=4;
    CHECK(DEV(CreateBuffer,&b,NULL,&indices));
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)indices,&s,&visible));
    D3D11_UNORDERED_ACCESS_VIEW_DESC u={.ViewDimension=D3D11_UAV_DIMENSION_BUFFER,.Buffer.NumElements=n};
    CHECK(DEV(CreateUnorderedAccessView,(ID3D11Resource*)indices,&u,&output));

    Culling *c=&r->cull;
    DROP(c->visible); DROP(c->output); DROP(c->indices);
    DROP(r->objects); DROP(r->instances);
    c->visible=visible;
    c->output=output;
    c->indices=indices;
    r->objects=objects;
    r->instances=instances;
    r->instance_capacity=n;
    r->shadow_valid=false;
    return true;
fail:
    DROP(visible); DROP(output); DROP(indices);
    DROP(objects); DROP(instances);
    return false;
}
