#include "s3de.h"
#include "../src/io/container.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

void test_binary(Renderer *r,World *w) {
    const wchar_t *model=L"out\\fixture.s3mesh",*tile=L"out\\fixture.s3tex";
    Arena scratch;
    assert(arena_init(&scratch,65536));
    assert(pack_mesh(&scratch,L"out\\fixture-\x0410.obj",model));
    assert(scratch.used==0);
    arena_free(&scratch);
    assert(pack_texture(L"assets\\paving.bmp",tile));
    assert(mesh_load_binary(r,tile)==MAX_MESHES);
    assert(texture_load_binary(r,model)==MAX_TEXTURES);
    unsigned original,packed;
    assert(render(r,w,NULL,(Vec3){0}) && renderer_probe(r,&original));
    w->mesh[0]=mesh_load_binary(r,model);
    w->material[0].texture=texture_load_binary(r,tile);
    assert(w->mesh[0]<MAX_MESHES && w->material[0].texture<MAX_TEXTURES);
    assert(render(r,w,NULL,(Vec3){0}) && renderer_probe(r,&packed));
    assert(original==packed);
    assert(write_binary(model,S3_MESH,UINT32_MAX,3,(Block){0},(Block){0}));
    assert(mesh_load_binary(r,model)==MAX_MESHES);
    assert(write_binary(tile,S3_RGBA,TEX_SIZE,TEX_SIZE,(Block){0},(Block){0}));
    assert(texture_load_binary(r,tile)==MAX_TEXTURES);
    printf("Packed OBJ + BMP: %08x\n",packed);
}
