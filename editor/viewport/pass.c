#include "pass.h"

static void draw_shape(Editor *e,Renderer *r,unsigned k,unsigned i) {
    Stage *s=shown(e);
    World *w=s->world;
    Box b=w->box[k];
    Mesh *mesh=r->meshes+w->mesh[k];
    if(!mesh->vertices) return;
    Transform t=transform_at((Vec3){0});
    t.scale=b.size;
    t.rotation=axis_angle((Vec3){0,1,0},b.yaw);
    Affine local;
    if(!affine_local(t,&local)) return;
    Affine a=affine_join(w->global[k],local);
    unsigned code=i==NO_ID?0:i+1;
    if(!e->running) for(unsigned j=i;j<OBJECTS;j=e->doc->items[j].parent) {
        if(e->selected[j]) { code+=32768; break; }
    }
    ShapeData data={.x=a.x,.y=a.y,.z=a.z,.origin=a.position,.code=code,
        .emission=w->material[k].emission,.tint=b.color};
    CTX(UpdateSubresource,(ID3D11Resource*)e->pass->object,0,NULL,&data,0,0);
    CTX(VSSetShaderResources,0,1,&mesh->vertices);
    CTX(IASetIndexBuffer,mesh->indices,DXGI_FORMAT_R32_UINT,0);
    CTX(DrawIndexed,mesh->count,0,0);
}
bool pass_draw(Renderer *r,void *context) {
    Editor *e=context;
    if(e->game || e->previewing) return true;
    SelectionPass *p=e->pass;
    if(!pass_resize(r,p)) return false;
    ProjectionData data={r->view,e->camera.position,e->ortho,p->w,p->h,e->layout.grid,e->dpi/96.f};
    CTX(UpdateSubresource,(ID3D11Resource*)p->scene,0,NULL,&data,0,0);
    ID3D11Buffer *buffers[]={p->scene,p->object};
    CTX(VSSetConstantBuffers,0,2,buffers);
    CTX(PSSetConstantBuffers,0,2,buffers);
    CTX(OMSetBlendState,NULL,NULL,UINT_MAX);
    CTX(OMSetDepthStencilState,NULL,0);
    CTX(RSSetState,NULL);
    D3D11_VIEWPORT viewport={0,0,p->w,p->h,0,1};
    CTX(RSSetViewports,1,&viewport);
    CTX(IASetPrimitiveTopology,D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    CTX(IASetInputLayout,NULL);
    ID3D11RenderTargetView *targets[]={p->target,r->target};
    CTX(OMSetRenderTargets,e->ortho?2:1,targets,p->depth);
    float zero[4]={0},bg[4]={.11f,.13f,.16f,1};
    CTX(ClearRenderTargetView,p->target,zero);
    if(e->ortho) CTX(ClearRenderTargetView,r->target,bg);
    CTX(ClearDepthStencilView,p->depth,D3D11_CLEAR_DEPTH,1,0);
    CTX(VSSetShader,p->shape,NULL,0);
    CTX(PSSetShader,p->identify,NULL,0);
    Stage *s=shown(e);
    bool drawn[OBJECTS]={0};
    for(unsigned i=0;i<OBJECTS;i++) if(e->doc->items[i].mask&BOX) {
        Entity id=s->ids[i];
        if(!alive(s->world,id)) continue;
        draw_shape(e,r,id.id,i);
        drawn[id.id]=true;
    }
    if(s->generated) for(unsigned k=0;k<s->world->capacity;k++)
        if(!drawn[k] && (s->world->mask[k]&BOX)) draw_shape(e,r,k,NO_ID);
    CTX(OMSetRenderTargets,1,&r->target,NULL);
    CTX(OMSetBlendState,p->blend,NULL,UINT_MAX);
    CTX(PSSetShaderResources,0,1,&p->ids);
    CTX(VSSetShader,p->screen,NULL,0);
    CTX(PSSetShader,p->overlay,NULL,0);
    CTX(Draw,3,0);
    ID3D11ShaderResourceView *empty=NULL;
    CTX(PSSetShaderResources,0,1,&empty);
    CTX(VSSetShaderResources,0,1,&empty);
    CTX(OMSetBlendState,NULL,NULL,UINT_MAX);
    return true;
}
