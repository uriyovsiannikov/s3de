#include "internal.h"

unsigned mesh_upload(Renderer *r,const MeshVertex *v,unsigned nv,const unsigned *indices,unsigned ni) {
    if(!v || !indices || !nv || !ni || ni%3 || r->mesh_count>=MAX_MESHES ||
       nv>UINT_MAX/sizeof(*v) || ni>UINT_MAX/sizeof(*indices)) return MAX_MESHES;
    for(unsigned i=0;i<ni;i++) if(indices[i]>=nv) return MAX_MESHES;
    Mesh m={.count=ni};
    for(unsigned i=0;i<nv;i++) {
        float d=dot3(v[i].position,v[i].position);
        float normal2=dot3(v[i].normal,v[i].normal);
        if(!isfinite(d) || !isfinite(normal2) || normal2<=0 ||
           !isfinite(v[i].u) || !isfinite(v[i].v)) return MAX_MESHES;
        m.radius=fmaxf(m.radius,d);
    }
    m.radius=sqrtf(m.radius);
    ID3D11Buffer *buffer=NULL;
    D3D11_BUFFER_DESC b={.ByteWidth=nv*sizeof(*v),.Usage=D3D11_USAGE_IMMUTABLE,
        .BindFlags=D3D11_BIND_SHADER_RESOURCE,.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED,
        .StructureByteStride=sizeof(*v)};
    D3D11_SUBRESOURCE_DATA data={.pSysMem=v};
    CHECK(DEV(CreateBuffer,&b,&data,&buffer));
    D3D11_SHADER_RESOURCE_VIEW_DESC sv={.ViewDimension=D3D11_SRV_DIMENSION_BUFFER,.Buffer.NumElements=nv};
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)buffer,&sv,&m.vertices));
    DROP(buffer);
    b=(D3D11_BUFFER_DESC){.ByteWidth=ni*sizeof(*indices),.Usage=D3D11_USAGE_IMMUTABLE,
        .BindFlags=D3D11_BIND_INDEX_BUFFER};
    data.pSysMem=indices;
    CHECK(DEV(CreateBuffer,&b,&data,&m.indices));
    r->meshes[r->mesh_count]=m;
    return r->mesh_count++;
fail:
    DROP(buffer);
    DROP(m.vertices);
    return MAX_MESHES;
}
