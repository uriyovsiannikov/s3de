#include "internal.h"

bool cull_create(Renderer *r) {
    Culling *c=&r->cull;
    D3D11_BUFFER_DESC b={.ByteWidth=20,.BindFlags=D3D11_BIND_UNORDERED_ACCESS,
        .MiscFlags=D3D11_RESOURCE_MISC_DRAWINDIRECT_ARGS|D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS};
    CHECK(DEV(CreateBuffer,&b,NULL,&c->args));
    D3D11_UNORDERED_ACCESS_VIEW_DESC u={.ViewDimension=D3D11_UAV_DIMENSION_BUFFER,
        .Format=DXGI_FORMAT_R32_TYPELESS,.Buffer={0,5,D3D11_BUFFER_UAV_FLAG_RAW}};
    CHECK(DEV(CreateUnorderedAccessView,(ID3D11Resource*)c->args,&u,&c->counts));
    return true;
fail:
    return false;
}
void cull_destroy(Culling *c) {
    DROP(c->reduce);
    DROP(c->filter); DROP(c->visible); DROP(c->output);
    DROP(c->counts); DROP(c->indices); DROP(c->args);
}
