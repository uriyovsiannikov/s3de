#include "internal.h"

static unsigned upload(Renderer *r,const MeshVertex *v,unsigned nv,const unsigned *indices,unsigned ni,bool animated) {
    if(!v || !indices || !nv || !ni || ni%3 ||
       nv>UINT_MAX/sizeof(*v) || ni>UINT_MAX/sizeof(*indices)) return MAX_MESHES;
    for(unsigned i=0;i<ni;i++) if(indices[i]>=nv) return MAX_MESHES;
    unsigned id=0;
    while(id<r->mesh_count && r->meshes[id].vertices) id++;
    if(id==MAX_MESHES) return MAX_MESHES;
    Mesh m={.animated_vertices=animated?nv:0,.count=ni,.bytes=nv*sizeof(*v)+ni*sizeof(*indices)};
    for(unsigned i=0;i<nv;i++) {
        float d=dot3(v[i].position,v[i].position);
        float normal2=dot3(v[i].normal,v[i].normal);
        if(!isfinite(d) || !isfinite(normal2) || normal2<=0 ||
           !isfinite(v[i].u) || !isfinite(v[i].v)) return MAX_MESHES;
        m.radius=fmaxf(m.radius,d);
    }
    m.radius=sqrtf(m.radius);
    ID3D11Buffer *buffer=NULL;
    D3D11_BUFFER_DESC b={.ByteWidth=nv*sizeof(*v),.Usage=animated?D3D11_USAGE_DEFAULT:D3D11_USAGE_IMMUTABLE,
        .BindFlags=D3D11_BIND_SHADER_RESOURCE|(animated?D3D11_BIND_UNORDERED_ACCESS:0),.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED,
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
    r->shadow_valid=false;
    r->meshes[id]=m;
    if(id==r->mesh_count) r->mesh_count++;
    return id;
fail:
    DROP(buffer);
    DROP(m.vertices);
    return MAX_MESHES;
}

void release_slot(Renderer *r,bool mesh,unsigned id) {
    if(!id) return;
    if(mesh && id<r->mesh_count) {
        r->lod[id].below=0;
        for(unsigned j=0;j<r->mesh_count;j++)
            if(r->lod[j].target==id) r->lod[j].below=0;
        r->shadow_valid=false;
        Mesh *m=&r->meshes[id];
        skin_free(m);
        DROP(m->vertices); DROP(m->indices);
        *m=(Mesh){0};
        while(r->mesh_count && !r->meshes[r->mesh_count-1].vertices) r->mesh_count--;
    } else if(!mesh && id<r->layers) {
        if(r->details) material_detail(r,id,(MaterialDetail){0});
        r->orm[id]=0;
        for(unsigned j=0;j<r->layers;j++) if(r->orm[j]==id) r->orm[j]=0;
        r->occupied[id]=false;
        while(r->layers && !r->occupied[r->layers-1]) r->layers--;
        trim_textures(r);
    }
}

bool mesh_lod(Renderer *r,unsigned source,unsigned simplified,float threshold) {
    if(source>=r->mesh_count || simplified>=r->mesh_count || !r->meshes[source].vertices ||
       !r->meshes[simplified].vertices || !isfinite(threshold) || threshold<0) return false;
    unsigned current=simplified;
    if(threshold>0) for(;;) {
        if(current==source) return false;
        if(!r->lod[current].below) break;
        current=r->lod[current].target;
    }
    r->lod[source].target=simplified;
    r->lod[source].below=threshold;
    return true;
}

unsigned mesh_upload(Renderer *r,const MeshVertex *v,unsigned nv,const unsigned *indices,unsigned ni) {
    return upload(r,v,nv,indices,ni,false);
}
unsigned stream_mesh(Renderer *r,const MeshVertex *v,unsigned nv,const unsigned *indices,unsigned ni) {
    return upload(r,v,nv,indices,ni,true);
}
