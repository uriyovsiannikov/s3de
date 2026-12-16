#include "../src/dx11/internal.h"
#undef NDEBUG
#include <assert.h>

void test_limits(Renderer *r) {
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
