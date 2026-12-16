#include "internal.h"

void hiz_free(Pyramid *p) {
    for(unsigned i=0;i<p->count;i++) {
        DROP(p->level[i]);
        DROP(p->write[i]);
    }
    DROP(p->all);
    *p=(Pyramid){0};
}
bool hiz_resize(Renderer *r,unsigned w,unsigned h) {
    Pyramid *p=&r->cull.z;
    p->width=p->height=1;
    while(p->width<(w+1)/2) p->width*=2;
    while(p->height<(h+1)/2) p->height*=2;
    for(unsigned n=max(p->width,p->height);n;n>>=1) p->count++;
    ID3D11Texture2D *tex=NULL;
    D3D11_TEXTURE2D_DESC t={.Width=p->width,.Height=p->height,.MipLevels=p->count,
        .ArraySize=1,.SampleDesc.Count=1,.Format=DXGI_FORMAT_R32_FLOAT,
        .BindFlags=D3D11_BIND_UNORDERED_ACCESS|D3D11_BIND_SHADER_RESOURCE};
    CHECK(DEV(CreateTexture2D,&t,NULL,&tex));
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)tex,NULL,&p->all));
    for(unsigned i=0;i<p->count;i++) {
        D3D11_SHADER_RESOURCE_VIEW_DESC s={.Format=t.Format,.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D,
            .Texture2D={i,1}};
        D3D11_UNORDERED_ACCESS_VIEW_DESC u={.Format=t.Format,.ViewDimension=D3D11_UAV_DIMENSION_TEXTURE2D,
            .Texture2D.MipSlice=i};
        CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)tex,&s,&p->level[i]));
        CHECK(DEV(CreateUnorderedAccessView,(ID3D11Resource*)tex,&u,&p->write[i]));
    }
    DROP(tex);
    return true;
fail:
    DROP(tex);
    return false;
}
void hiz_build(Renderer *r) {
    Pyramid *p=&r->cull.z;
    ID3D11ShaderResourceView *none=NULL;
    ID3D11UnorderedAccessView *off=NULL;
    CTX(CSSetShader,r->cull.reduce,NULL,0);
    for(unsigned i=0;i<p->count;i++) {
        CTX(CSSetShaderResources,10,1,i?&p->level[i-1]:&r->depth);
        CTX(CSSetUnorderedAccessViews,3,1,&p->write[i],NULL);
        CTX(Dispatch,max(1u,((p->width>>i)+7)/8),max(1u,((p->height>>i)+7)/8),1);
        CTX(CSSetUnorderedAccessViews,3,1,&off,NULL);
    }
    CTX(CSSetShaderResources,10,1,&none);
}
