#include "internal.h"
#include "../animation/model.h"

unsigned animation_upload(Renderer *r,const AnimatedModel *m) {
    if(!m || !r) return MAX_MESHES;
    return stream_mesh(r,m->output,m->mesh.nv,m->mesh.indices,m->mesh.ni);
}
bool animation_update(Renderer *r,unsigned id,const AnimatedModel *m) {
    return m && stream_update(r,id,m->output,m->mesh.nv,m->mesh.ni);
}
bool stream_update(Renderer *r,unsigned id,const MeshVertex *vertices,unsigned nv,unsigned ni) {
    if(!r || !vertices || id>=r->mesh_count) return false;
    Mesh *mesh=r->meshes+id;
    if(mesh->animated_vertices!=nv || mesh->count!=ni || !nv) return false;
    float radius=0;
    for(unsigned i=0;i<nv;i++) {
        Vec3 p=vertices[i].position;
        float d=dot3(p,p);
        if(!isfinite(d) || !finite3(vertices[i].normal) || !isfinite(vertices[i].u) || !isfinite(vertices[i].v)) return false;
        radius=fmaxf(radius,d);
    }
    r->shadow_valid=false;
    mesh->radius=sqrtf(radius);
    ID3D11Resource *buffer=NULL;
    ID3D11ShaderResourceView_GetResource(mesh->vertices,&buffer);
    CTX(UpdateSubresource,buffer,0,NULL,vertices,0,0);
    DROP(buffer);
    return true;
}
