#include "internal.h"

void compute_lighting(Renderer *r) {
    ID3D11ShaderResourceView *none=NULL;
    ID3D11UnorderedAccessView *off=NULL;
    CTX(PSSetShaderResources,2,1,&none);
    CTX(CSSetShader,r->cs,NULL,0);
    CTX(CSSetConstantBuffers,0,1,&r->frame);
    CTX(CSSetShaderResources,1,1,&r->depth);
    CTX(CSSetUnorderedAccessViews,0,1,&r->tiles,NULL);
    CTX(Dispatch,(r->width+15)/16,(r->height+15)/16,1);
    CTX(CSSetUnorderedAccessViews,0,1,&off,NULL);
    CTX(CSSetShaderResources,1,1,&none);

    if(r->cull.enabled) {
        hiz_build(r);
        r->cull.occlusion=true;
        CTX(CSSetShaderResources,10,1,&r->cull.z.all);
    }
    post_occlusion(r);
}
