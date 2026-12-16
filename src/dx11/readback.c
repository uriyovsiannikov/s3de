#include "internal.h"

bool renderer_probe(Renderer *r,unsigned *rgba) {
    ID3D11Texture2D *pixel=NULL;
    D3D11_TEXTURE2D_DESC t={.Width=1,.Height=1,.MipLevels=1,.ArraySize=1,
        .Format=DXGI_FORMAT_R8G8B8A8_UNORM,.SampleDesc.Count=1,.Usage=D3D11_USAGE_STAGING,
        .CPUAccessFlags=D3D11_CPU_ACCESS_READ};
    CHECK(DEV(CreateTexture2D,&t,NULL,&pixel));
    unsigned x=r->width/2,y=r->height/2;
    D3D11_BOX box={x,y,0,x+1,y+1,1};
    CTX(CopySubresourceRegion,(ID3D11Resource*)pixel,0,0,0,0,(ID3D11Resource*)r->color,0,&box);
    D3D11_MAPPED_SUBRESOURCE map;
    CHECK(CTX(Map,(ID3D11Resource*)pixel,0,D3D11_MAP_READ,0,&map));
    memcpy(rgba,map.pData,4);
    CTX(Unmap,(ID3D11Resource*)pixel,0);
    DROP(pixel);
    return true;
fail:
    DROP(pixel);
    return false;
}
