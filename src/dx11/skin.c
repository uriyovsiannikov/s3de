#include "internal.h"
#include "../animation/model.h"

_Static_assert(sizeof(Joint)==100 && sizeof(Influence)==32,"Compute skin layout");
void skin_free(Mesh *mesh) {
    for(unsigned i=0;i<3;i++) DROP(mesh->skin_inputs[i]);
    DROP(mesh->skin_output);
    mesh->rest=NULL;
}
static bool prepare(Renderer *r,Mesh *mesh,const AnimatedModel *m) {
    ID3D11Buffer *buffer=NULL;
    ID3D11Resource *output=NULL;
    unsigned sizes[]={sizeof(MeshVertex),sizeof(Influence),sizeof(Joint)};
    unsigned counts[]={m->mesh.nv,m->mesh.nv,m->joint_count};
    const void *sources[]={m->mesh.vertices,m->influences,m->joints};
    size_t bytes=0;
    for(unsigned i=0;i<3;i++) {
        D3D11_BUFFER_DESC b={.ByteWidth=sizes[i]*counts[i],.BindFlags=D3D11_BIND_SHADER_RESOURCE,
            .MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED,.StructureByteStride=sizes[i]};
        D3D11_SUBRESOURCE_DATA data={.pSysMem=sources[i]};
        D3D11_SHADER_RESOURCE_VIEW_DESC s={.ViewDimension=D3D11_SRV_DIMENSION_BUFFER,
            .Buffer.NumElements=counts[i]};
        CHECK(DEV(CreateBuffer,&b,&data,&buffer));
        CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)buffer,&s,&mesh->skin_inputs[i]));
        DROP(buffer);
        bytes+=b.ByteWidth;
    }
    ID3D11ShaderResourceView_GetResource(mesh->vertices,&output);
    D3D11_UNORDERED_ACCESS_VIEW_DESC u={.ViewDimension=D3D11_UAV_DIMENSION_BUFFER,
        .Buffer.NumElements=m->mesh.nv};
    CHECK(DEV(CreateUnorderedAccessView,output,&u,&mesh->skin_output));
    DROP(output);
    mesh->bytes+=bytes;
    mesh->joint_count=m->joint_count;
    mesh->rest=m->mesh.vertices;
    for(unsigned i=0;i<m->mesh.nv;i++) {
        Vec3 p=mesh->rest[i].position;
        mesh->rest_radius=fmaxf(mesh->rest_radius,sqrtf(dot3(p,p)));
    }
    return true;
fail:
    DROP(buffer); DROP(output);
    skin_free(mesh);
    return false;
}
bool animation_gpu(Renderer *r,unsigned id,const AnimatedModel *m) {
    if(!r || !m || id>=r->mesh_count) return false;
    Mesh *mesh=r->meshes+id;
    if(mesh->animated_vertices!=m->mesh.nv || mesh->count!=m->mesh.ni) return false;
    if(!mesh->skin_output && !prepare(r,mesh,m)) return false;
    if(mesh->rest!=m->mesh.vertices || mesh->joint_count!=m->joint_count) return false;
    float radius=0;
    for(unsigned i=0;i<m->joint_count;i++) {
        Affine a=m->joints[i].pose;
        float offset=sqrtf(dot3(a.position,a.position));
        radius=fmaxf(radius,offset+mesh->rest_radius*affine_stretch(a));
    }
    ID3D11Resource *palette=NULL;
    ID3D11ShaderResourceView_GetResource(mesh->skin_inputs[2],&palette);
    CTX(UpdateSubresource,palette,0,NULL,m->joints,0,0);
    DROP(palette);
    ID3D11ShaderResourceView *empty[3]={0};
    ID3D11UnorderedAccessView *none=NULL;
    CTX(VSSetShaderResources,3,1,empty);
    CTX(CSSetShaderResources,30,3,mesh->skin_inputs);
    CTX(CSSetUnorderedAccessViews,5,1,&mesh->skin_output,NULL);
    CTX(CSSetShader,r->skin,NULL,0);
    unsigned groups=(m->mesh.nv+63)/64;
    CTX(Dispatch,groups>32768?32768:groups,(groups+32767)/32768,1);
    CTX(CSSetUnorderedAccessViews,5,1,&none,NULL);
    CTX(CSSetShaderResources,30,3,empty);
    mesh->radius=radius;
    r->shadow_valid=false;
    return true;
}
