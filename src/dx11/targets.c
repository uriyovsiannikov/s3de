#include "internal.h"

static void release_views(Renderer *r) {
    ui_release(r,false);
    if(r->c) ID3D11DeviceContext_ClearState(r->c);
    hiz_free(&r->cull.z);
    DROP(r->target); DROP(r->color); DROP(r->z); DROP(r->read_z); DROP(r->depth);
    DROP(r->mask); DROP(r->tiles);
}
void renderer_destroy(Renderer *r) {
    if(!r) return;
    release_views(r);
    ui_release(r,true);
    for(unsigned i=0;i<r->mesh_count;i++) {
        skin_free(&r->meshes[i]);
        DROP(r->meshes[i].vertices);
        DROP(r->meshes[i].indices);
    }
    for(unsigned i=0;i<POPULATIONS;i++) population_clear(r,i);
    DROP(r->populations.filter); DROP(r->populations.vs); DROP(r->populations.shadow);
    sparks_destroy(&r->sparks);
    lines_destroy(&r->lines);
    timer_destroy(&r->timer);
    cull_destroy(&r->cull);
    post_release_views(&r->post);
    post_destroy(&r->post);
    for(unsigned i=0;i<3;i++) {
        DROP(r->commands[i]); DROP(r->deferred[i]); DROP(r->shadow_depth[i]);
    }
    DROP(r->shadow_map); DROP(r->compare); DROP(r->shadow_vs);
    DROP(r->mip_view); DROP(r->mip_source);
    DROP(r->radiance); DROP(r->probe_data);
    DROP(r->details); DROP(r->hd_maps); DROP(r->detail_buffer);
    DROP(r->textures); DROP(r->atlas); DROP(r->wrap);
    DROP(r->objects); DROP(r->instances); DROP(r->frame); DROP(r->batch);
    DROP(r->vs); DROP(r->cs); DROP(r->skin); DROP(r->ps); DROP(r->ps_detail); DROP(r->decode_bc); DROP(r->equal);
    DROP(r->probe);
    DROP(r->swap); DROP(r->c); DROP(r->d);
}
bool renderer_resize(Renderer *r,unsigned w,unsigned h) {
    if(!w || !h) return false;
    if(r->target && r->output_w==w && r->output_h==h) return true;
    release_views(r);
    D3D11_TEXTURE2D_DESC t={.Width=w,.Height=h,.MipLevels=1,.ArraySize=1,
        .Format=DXGI_FORMAT_B8G8R8A8_UNORM,.SampleDesc.Count=1,.BindFlags=D3D11_BIND_RENDER_TARGET};
    if(r->swap) {
        CHECK(IDXGISwapChain_ResizeBuffers(r->swap,0,w,h,DXGI_FORMAT_UNKNOWN,0));
        CHECK(IDXGISwapChain_GetBuffer(r->swap,0,&IID_ID3D11Texture2D,(void**)&r->color));
    } else CHECK(DEV(CreateTexture2D,&t,NULL,&r->color));
    CHECK(DEV(CreateRenderTargetView,(ID3D11Resource*)r->color,NULL,&r->target));
    r->scale=1;
    r->output_w=w; r->output_h=h;
    r->post.sequence=0;
    return scene_resize(r,w,h);
fail:
    release_views(r);
    return false;
}
bool scene_resize(Renderer *r,unsigned w,unsigned h) {
    ID3D11DeviceContext_ClearState(r->c);
    hiz_free(&r->cull.z);
    DROP(r->z); DROP(r->read_z); DROP(r->depth);
    DROP(r->mask); DROP(r->tiles);
    ID3D11Texture2D *tex=NULL;
    D3D11_TEXTURE2D_DESC t={.Width=w,.Height=h,.MipLevels=1,.ArraySize=1,.SampleDesc.Count=1};
    t.Format=DXGI_FORMAT_R32_TYPELESS;
    t.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
    CHECK(DEV(CreateTexture2D,&t,NULL,&tex));
    D3D11_DEPTH_STENCIL_VIEW_DESC ds={.Format=DXGI_FORMAT_D32_FLOAT,.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D};
    CHECK(DEV(CreateDepthStencilView,(ID3D11Resource*)tex,&ds,&r->z));
    ds.Flags=D3D11_DSV_READ_ONLY_DEPTH;
    CHECK(DEV(CreateDepthStencilView,(ID3D11Resource*)tex,&ds,&r->read_z));
    D3D11_SHADER_RESOURCE_VIEW_DESC sv={.Format=DXGI_FORMAT_R32_FLOAT,
        .ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D,.Texture2D.MipLevels=1};
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)tex,&sv,&r->depth));
    DROP(tex);
    t.Width=(w+15)/16; t.Height=(h+15)/16;
    t.Format=DXGI_FORMAT_R32G32_UINT;
    t.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_UNORDERED_ACCESS;
    CHECK(DEV(CreateTexture2D,&t,NULL,&tex));
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)tex,NULL,&r->mask));
    CHECK(DEV(CreateUnorderedAccessView,(ID3D11Resource*)tex,NULL,&r->tiles));
    DROP(tex);
    if(!post_resize(r,w,h) || !hiz_resize(r,w,h)) goto fail;
    r->width=w; r->height=h;
    return true;
fail:
    DROP(tex);
    release_views(r);
    return false;
}
