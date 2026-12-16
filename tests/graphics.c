#include "../src/dx11/internal.h"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>

static void verify_layer(Renderer *r,unsigned layer,unsigned expected) {
    D3D11_TEXTURE2D_DESC t={.Width=1,.Height=1,.MipLevels=1,.ArraySize=1,
        .Format=DXGI_FORMAT_R8G8B8A8_UNORM,.SampleDesc.Count=1,.Usage=D3D11_USAGE_STAGING,
        .CPUAccessFlags=D3D11_CPU_ACCESS_READ};
    ID3D11Texture2D *pixel=NULL;
    assert(SUCCEEDED(DEV(CreateTexture2D,&t,NULL,&pixel)));
    D3D11_BOX box={0,0,0,1,1,1};
    for(unsigned i=0;i<ATLAS_MIPS;i++) {
        CTX(CopySubresourceRegion,(ID3D11Resource*)pixel,0,0,0,0,(ID3D11Resource*)r->atlas,
            layer*ATLAS_MIPS+i,&box);
        D3D11_MAPPED_SUBRESOURCE map;
        assert(SUCCEEDED(CTX(Map,(ID3D11Resource*)pixel,0,D3D11_MAP_READ,0,&map)));
        unsigned value=*(unsigned*)map.pData;
        CTX(Unmap,(ID3D11Resource*)pixel,0);
        if(value!=expected) fprintf(stderr,"layer %u mip %u = %08x\n",layer,i,value);
        assert(value==expected);
    }
    DROP(pixel);
}
static unsigned sample(Renderer *r,World *w,Camera c) {
    unsigned pixel;
    assert(render_camera(r,w,NULL,c));
    assert(renderer_probe(r,&pixel));
    return pixel;
}
void test_graphics(Renderer *r,World *w) {
    world_reset(w);
    spawn(w,(Vec3){0});
    spawn(w,(Vec3){0});
    Camera top={{0,4,0},0,-1.57079633f};
    w->mask[0]=POSITION|BOX;
    w->local[0].position=(Vec3){0,-1,0};
    w->box[0]=(Box){{5,1,5},0,{1,1,1}};
    unsigned lit=sample(r,w,top)&255;
    w->mask[1]=POSITION|BOX;
    w->local[1].position=(Vec3){1.75f,3.5f,-.875f};
    w->box[1]=(Box){{.24f,.24f,.24f},0,{1,1,1}};
    unsigned shade=sample(r,w,top)&255;
    FrameStats stats=renderer_stats(r);
    assert(stats.visible==1 && stats.submitted==2 && stats.draws==3);
    assert(stats.triangles==48 && stats.present_ms>=0);
    printf("Sun %u, shadow %u\n",lit,shade);
    assert((sample(r,w,top)&255)==shade && renderer_stats(r).draws==2);
    w->local[1].position.x+=8;
    assert((sample(r,w,top)&255)==lit && renderer_stats(r).draws==3);
    assert(lit>140 && shade<90 && shade>60);

    const MeshVertex v[]={{{-1,-1,0},{0,0,-1},0,0},{{0,1,0},{0,0,-1},.5f,1},
                          {{1,-1,0},{0,0,-1},1,0}};
    const unsigned indices[]={0,1,2};
    assert(mesh_upload(r,v,2,indices,3)==MAX_MESHES);
    unsigned id=mesh_upload(r,v,3,indices,3);
    assert(id>0 && id<MAX_MESHES);
    uint32_t green[TEX_SIZE*TEX_SIZE];
    for(unsigned i=0;i<TEX_SIZE*TEX_SIZE;i++) green[i]=0xff00ff00;
    unsigned layer=texture_upload(r,green);
    assert(layer>0 && layer<MAX_TEXTURES);
    verify_layer(r,layer,green[0]);
    w->local[0].position=(Vec3){0,0,9};
    w->local[1].position=(Vec3){0,0,2};
    w->mesh[1]=id;
    w->material[1]=(Material){layer,1,1};
    unsigned pixel=sample(r,w,(Camera){0});
    printf("Textured triangle ABGR %08x\n",pixel);
    fflush(stdout);
    assert(((pixel>>8)&255)>220 && (pixel&255)<40 && ((pixel>>16)&255)<40);
}
