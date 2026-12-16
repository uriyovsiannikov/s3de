#include "internal.h"
#include "../scene/probes.h"

bool renderer_probes(Renderer *r,const Probes *p,float diffuse,float specular) {
    if(!r || !(diffuse>=0 && diffuse<=16 && specular>=0 && specular<=16)) return false;
    if(!p) {
        DROP(r->radiance); DROP(r->probe_data);
        r->probe_capacity=0;
        return true;
    }
    if(!p->ready) return false;
    ID3D11Buffer *buffer=NULL;
    ID3D11ShaderResourceView *view=NULL;
    if(p->count>r->probe_capacity) {
        unsigned n=p->count*6+3;
        D3D11_BUFFER_DESC b={.ByteWidth=n*16,.StructureByteStride=16,
            .BindFlags=D3D11_BIND_SHADER_RESOURCE,.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED};
        CHECK(DEV(CreateBuffer,&b,NULL,&buffer));
        D3D11_SHADER_RESOURCE_VIEW_DESC s={.ViewDimension=D3D11_SRV_DIMENSION_BUFFER,.Buffer.NumElements=n};
        CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)buffer,&s,&view));
        DROP(r->radiance); DROP(r->probe_data);
        r->radiance=view; r->probe_data=buffer; r->probe_capacity=p->count;
    }
    ProbeGrid g=p->grid;
    ProbeFace params[]={{g.origin,g.step},{{g.x,g.y,g.z},diffuse},{{specular,0,0},0}};
    D3D11_BOX range={0,0,0,sizeof(params),1,1};
    CTX(UpdateSubresource,(ID3D11Resource*)r->probe_data,0,&range,params,0,0);
    range.left=range.right;
    range.right+=p->count*6*sizeof(ProbeFace);
    CTX(UpdateSubresource,(ID3D11Resource*)r->probe_data,0,&range,p->faces,0,0);
    return true;
fail:
    DROP(buffer); DROP(view);
    return false;
}
