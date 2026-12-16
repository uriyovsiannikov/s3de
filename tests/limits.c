#include "../src/dx11/internal.h"
#undef NDEBUG
#include <assert.h>

void test_limits(Renderer *r) {
    unsigned position[PASS_COUNT]={0};
    for(unsigned i=0;i<PASS_COUNT;i++) {
        unsigned pass=r->execution[i];
        assert(pass<PASS_COUNT && !position[pass]);
        position[pass]=i+1;
    }
    assert(position[PASS_DEPTH]<position[PASS_LIGHTS]);
    assert(position[PASS_LIGHTS]<position[PASS_SHADING]);
    assert(position[PASS_SHADOW]<position[PASS_SHADING]);
    assert(position[PASS_SHADING]<position[PASS_POST]);
    assert(renderer_resize(r,131,97));
    ID3D11RenderTargetView *ao=r->post.ao.rt,*glow=r->post.glow.rt;
    ID3D11RenderTargetView_AddRef(ao);
    ID3D11RenderTargetView_AddRef(glow);
    assert(renderer_resize(r,132,98));
    assert(ao==r->post.ao.rt && glow==r->post.glow.rt);
    DROP(ao); DROP(glow);
    AssetMemory before=renderer_memory(r);
    unsigned meshes[80],textures[80];
    uint32_t pixels[TEX_SIZE*TEX_SIZE]={0};
    for(unsigned i=0;i<80;i++) {
        meshes[i]=mesh_load_binary(r,L"out/triangle.s3mesh");
        textures[i]=texture_upload(r,pixels);
        assert(meshes[i]<MAX_MESHES && textures[i]<MAX_TEXTURES);
    }
    AssetMemory high=renderer_memory(r);
    assert(high.meshes==before.meshes+80 && high.layers==before.layers+80);
    for(unsigned i=80;i;i--) {
        release_slot(r,true,meshes[i-1]);
        release_slot(r,false,textures[i-1]);
    }
    AssetMemory end=renderer_memory(r);
    assert(end.mesh_bytes==before.mesh_bytes && end.layers==before.layers);
    assert(end.atlas_bytes<high.atlas_bytes);
}
