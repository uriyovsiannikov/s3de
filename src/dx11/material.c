#include "internal.h"
bool detail_valid(MaterialDetail,unsigned);
_Static_assert(sizeof(MaterialDetail)==48,"HLSL material layout");

bool material_maps(Renderer *r,unsigned side,unsigned n,const uint32_t *rgba) {
    if(!r || !side || side>4096 || (side&(side-1)) || !n || n>MAX_TEXTURES ||
       n<r->hd_layers || !rgba || (uint64_t)side*side*n>268435456) return false;
    ID3D11Texture2D *t=NULL;
    ID3D11ShaderResourceView *view=NULL;
    unsigned mips=1;
    for(unsigned w=side;w>1;w>>=1) mips++;
    D3D11_TEXTURE2D_DESC desc={.Width=side,.Height=side,.ArraySize=n,.MipLevels=mips,
        .Format=DXGI_FORMAT_R8G8B8A8_UNORM,.SampleDesc.Count=1,
        .BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET,
        .MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS};
    CHECK(DEV(CreateTexture2D,&desc,NULL,&t));
    D3D11_SHADER_RESOURCE_VIEW_DESC srv={.Format=desc.Format,
        .ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2DARRAY,.Texture2DArray={0,mips,0,n}};
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)t,&srv,&view));
    for(unsigned i=0;i<n;i++)
        CTX(UpdateSubresource,(ID3D11Resource*)t,i*mips,NULL,rgba+i*side*side,side*4,0);
    CTX(GenerateMips,view);
    DROP(t); DROP(r->hd_maps);
    r->hd_maps=view;
    r->hd_layers=n;
    return true;
fail:
    DROP(t); DROP(view);
    return false;
}
bool material_detail(Renderer *r,unsigned id,MaterialDetail d) {
    if(!r || !id || id>=r->layers || !r->occupied[id] || !detail_valid(d,r->hd_layers)) return false;
    if(!r->detail_buffer) {
        Arena zero;
        if(!arena_init(&zero,sizeof(d)*MAX_TEXTURES)) return false;
        D3D11_BUFFER_DESC b={.ByteWidth=sizeof(d)*MAX_TEXTURES,.BindFlags=D3D11_BIND_SHADER_RESOURCE,
            .MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED,.StructureByteStride=sizeof(d)};
        D3D11_SUBRESOURCE_DATA init={.pSysMem=zero.data};
        HRESULT result=DEV(CreateBuffer,&b,&init,&r->detail_buffer);
        arena_free(&zero);
        CHECK(result);
        D3D11_SHADER_RESOURCE_VIEW_DESC srv={.ViewDimension=D3D11_SRV_DIMENSION_BUFFER,
            .Buffer.NumElements=MAX_TEXTURES};
        CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)r->detail_buffer,&srv,&r->details));
    }
    if(r->scatters[id]!=(d.subsurface>0)) {
        if(d.subsurface>0) r->scattering_layers++;
        else r->scattering_layers--;
        r->scatters[id]=d.subsurface>0;
    }
    D3D11_BOX box={id*sizeof(d),0,0,(id+1)*sizeof(d),1,1};
    CTX(UpdateSubresource,(ID3D11Resource*)r->detail_buffer,0,&box,&d,0,0);
    return true;
fail:
    DROP(r->detail_buffer);
    return false;
}
