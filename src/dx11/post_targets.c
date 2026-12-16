#include "internal.h"

static void release_image(Image *);
static bool image_create(Renderer *r,Image *out,unsigned w,unsigned h,DXGI_FORMAT format) {
    if(out->rt && out->srv && out->width==w && out->height==h && out->format==format)
        return true;
    release_image(out);
    out->width=w;
    out->height=h;
    out->format=format;
    ID3D11Texture2D *tex=NULL;
    bool sky=out==&r->post.sky;
    D3D11_TEXTURE2D_DESC t={.Width=w,.Height=h,.MipLevels=sky?0:1,.MiscFlags=sky?D3D11_RESOURCE_MISC_GENERATE_MIPS:0,.ArraySize=1,.Format=format,
        .SampleDesc.Count=1,.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE};
    CHECK(DEV(CreateTexture2D,&t,NULL,&tex));
    CHECK(DEV(CreateRenderTargetView,(ID3D11Resource*)tex,NULL,&out->rt));
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)tex,NULL,&out->srv));
    DROP(tex);
    return true;
fail:
    DROP(tex);
    return false;
}
bool post_init(Renderer *r) {
    D3D11_SAMPLER_DESC s={.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR,.MaxLOD=10,
        .AddressU=D3D11_TEXTURE_ADDRESS_CLAMP,.AddressV=D3D11_TEXTURE_ADDRESS_CLAMP,
        .AddressW=D3D11_TEXTURE_ADDRESS_CLAMP,.MaxAnisotropy=1,.ComparisonFunc=D3D11_COMPARISON_NEVER};
    CHECK(DEV(CreateSamplerState,&s,&r->post.clamp));
    return true;
fail:
    return false;
}
bool post_resize(Renderer *r,unsigned w,unsigned h) {
    DXGI_FORMAT hdr=DXGI_FORMAT_R16G16B16A16_FLOAT;
    return image_create(r,&r->post.hdr,w,h,hdr) &&
           image_create(r,&r->post.ao,(w+1)/2,(h+1)/2,DXGI_FORMAT_R16G16_FLOAT) &&
           image_create(r,&r->post.glow,(w+3)/4,(h+3)/4,hdr) &&
           image_create(r,&r->post.scratch,(w+3)/4,(h+3)/4,hdr);
}
static void release_image(Image *image) {
    DROP(image->srv);
    DROP(image->rt);
}
void post_release_views(Post *p) {
    release_image(&p->skin);
    release_image(&p->ao);
    release_image(&p->sky);
    release_image(&p->mist);
    for(int i=0;i<2;i++) { release_image(p->history+i); release_image(p->meter+i); }
    release_image(&p->scene);
    release_image(&p->hdr);
    release_image(&p->glow);
    release_image(&p->scratch);
}
void post_destroy(Post *p) {
    DROP(p->bright); DROP(p->blur_x); DROP(p->blur_y);
    DROP(p->occlusion); DROP(p->volume);
    DROP(p->diffuse);
    DROP(p->resolve); DROP(p->expose);
    DROP(p->tone); DROP(p->atmosphere); DROP(p->outdoor);
    DROP(p->fullscreen);
    DROP(p->clamp);
}

bool sky_prepare(Renderer *r) {
    if(r->output_w!=r->post.history[0].width || r->output_h!=r->post.history[0].height) r->post.sequence=0;
    for(unsigned i=0;i<2;i++) {
        if(!image_create(r,r->post.history+i,r->output_w,r->output_h,DXGI_FORMAT_R16G16B16A16_FLOAT) ||
           !image_create(r,r->post.meter+i,1,1,DXGI_FORMAT_R16_FLOAT)) return false;
    }
    if(r->env.fog>0 && !image_create(r,&r->post.mist,(r->width+1)/2,(r->height+1)/2,
                                     DXGI_FORMAT_R16G16B16A16_FLOAT)) return false;
    return image_create(r,&r->post.scene,r->width,r->height,DXGI_FORMAT_R16G16B16A16_FLOAT) &&
        image_create(r,&r->post.sky,256,128,DXGI_FORMAT_R16G16B16A16_FLOAT);
}

bool diffusion_prepare(Renderer *r) {
    if(!r->scattering_layers) {
        release_image(&r->post.skin);
        return true;
    }
    return image_create(r,&r->post.skin,r->width,r->height,DXGI_FORMAT_R16G16B16A16_FLOAT);
}
