#include "internal.h"

bool renderer_probe(Renderer *r,unsigned *rgba) {
    ID3D11Texture2D *pixel=r->probe;
    D3D11_TEXTURE2D_DESC t={.Width=1,.Height=1,.MipLevels=1,.ArraySize=1,
        .Format=DXGI_FORMAT_B8G8R8A8_UNORM,.SampleDesc.Count=1,.Usage=D3D11_USAGE_STAGING,
        .CPUAccessFlags=D3D11_CPU_ACCESS_READ};
    if(!pixel) CHECK(DEV(CreateTexture2D,&t,NULL,&pixel));
    r->probe=pixel;
    unsigned x=r->output_w/2,y=r->output_h/2;
    D3D11_BOX box={x,y,0,x+1,y+1,1};
    CTX(CopySubresourceRegion,(ID3D11Resource*)pixel,0,0,0,0,(ID3D11Resource*)r->color,0,&box);
    D3D11_MAPPED_SUBRESOURCE map;
    CHECK(CTX(Map,(ID3D11Resource*)pixel,0,D3D11_MAP_READ,0,&map));
    unsigned bgra;
    memcpy(&bgra,map.pData,4);
    *rgba=(bgra&0xff00ff00u)|((bgra&255)<<16)|((bgra>>16)&255);
    CTX(Unmap,(ID3D11Resource*)pixel,0);
    return true;
fail:
    return false;
}
