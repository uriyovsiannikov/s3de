#include <string.h>
#include "effects.h"
void test_material(Renderer *r,World *w,unsigned layer) {
    world_reset(w);
    unsigned id=block(w,(Vec3){0,0,4},(Vec3){2,2,1});
    w->material[id]=(Material){layer,1,1};
    MaterialDetail d={.base=1,.height=.04f,.coat=.2f,.coat_roughness=.4f,.anisotropy=.3f,.subsurface=.1f};
    const wchar_t *path=L"out/surface.s3mat";
    MaterialDetail copy;
    assert(material_save(path,d) && material_load(path,&copy) && !memcmp(&d,&copy,sizeof(d)));
    assert(!material_save(path,(MaterialDetail){.coat=2}));
    Arena a;
    assert(arena_init(&a,8*1024*1024));
    uint32_t *pixels=TAKE(&a,uint32_t,2097152);
    for(unsigned i=0;i<2097152;i++) pixels[i]=i<1048576?0x800000ff:0x8000ff00;
    assert(material_maps(r,1024,2,pixels));
    arena_free(&a);
    assert(material_detail(r,layer,d));
    RenderSettings settings={.exposure=1};
    unsigned bright=red_pixel(r,w,(Camera){0},settings);
    d.world_scale=1; d.rock=2; d.slope=.4f; d.blend=.2f;
    assert(material_detail(r,layer,d));
    unsigned dark=red_pixel(r,w,(Camera){0},settings);
    printf("HD material, red channel %u -> %u\n",bright,dark);
    assert(bright>dark+80 && material_detail(r,layer,(MaterialDetail){0}));
}
