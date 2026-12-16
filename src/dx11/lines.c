#include "internal.h"

void lines_destroy(Lines *l) {
    DROP(l->vs); DROP(l->ps); DROP(l->srv); DROP(l->buffer);
    arena_free(&l->storage);
}
bool debug_reserve(Renderer *r,unsigned count) {
    Lines *l=&r->lines;
    if(count<=l->capacity/2) return true;
    if(count>1000000) return false;
    Lines next={.capacity=count*2};
    unsigned bytes=next.capacity*sizeof(LineVertex);
    if(!arena_init(&next.storage,bytes)) return false;
    next.vertices=TAKE(&next.storage,LineVertex,next.capacity);
    D3D11_BUFFER_DESC b={.ByteWidth=bytes,.BindFlags=D3D11_BIND_SHADER_RESOURCE,
        .MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED,.StructureByteStride=sizeof(LineVertex)};
    CHECK(DEV(CreateBuffer,&b,NULL,&next.buffer));
    D3D11_SHADER_RESOURCE_VIEW_DESC s={.ViewDimension=D3D11_SRV_DIMENSION_BUFFER,
        .Buffer.NumElements=next.capacity};
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)next.buffer,&s,&next.srv));
    next.vs=l->vs; next.ps=l->ps;
    l->vs=NULL; l->ps=NULL;
    lines_destroy(l);
    *l=next;
    return true;
fail:
    lines_destroy(&next);
    return false;
}
static bool line(Lines *l,Vec3 a,Vec3 b,Vec3 color,bool screen) {
    if(l->count>=l->capacity) return false;
    l->vertices[l->count++]=(LineVertex){a,color,screen};
    l->vertices[l->count++]=(LineVertex){b,color,screen};
    return true;
}
bool debug_line(Renderer *r,Vec3 a,Vec3 b,Vec3 color) { return line(&r->lines,a,b,color,false); }
bool debug_screen_line(Renderer *r,Vec3 a,Vec3 b,Vec3 color) { return line(&r->lines,a,b,color,true); }

void lines_draw(Renderer *r) {
    Lines *l=&r->lines;
    if(!l->count) return;
    D3D11_BOX range={0,0,0,l->count*sizeof(LineVertex),1,1};
    CTX(UpdateSubresource,(ID3D11Resource*)l->buffer,0,&range,l->vertices,0,0);
    CTX(IASetPrimitiveTopology,D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    CTX(OMSetRenderTargets,1,&r->target,NULL);
    CTX(VSSetShaderResources,11,1,&l->srv);
    CTX(VSSetShader,l->vs,NULL,0);
    CTX(PSSetShader,l->ps,NULL,0);
    CTX(Draw,l->count,0);
    r->stats.post_draws++;
    l->count=0;
}
