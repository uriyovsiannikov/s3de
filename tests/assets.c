#include "s3de.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

static unsigned from_text(Renderer *r,Arena *a,const char *text) {
    const wchar_t *path=L"out\\fixture-\x0410.obj";
    FILE *f=_wfopen(path,L"wb");
    assert(f);
    assert(fputs(text,f)>=0);
    assert(fclose(f)==0);
    size_t before=a->used;
    unsigned mesh=mesh_load_obj(r,a,path);
    assert(a->used==before);
    return mesh;
}
#define QUAD "v -1 -1 0\nv 1 -1 0\nv 1 1 0\nv -1 1 0\n"

void test_binary(Renderer *,World *);
void test_assets(Renderer *r,World *w,Arena *scratch) {
    assert(texture_load(r,L"assets\\missing.bmp")==MAX_TEXTURES);
    assert(texture_load(r,L"assets\\lantern.obj")==MAX_TEXTURES);
    assert(mesh_load_obj(r,scratch,L"assets\\missing.obj")==MAX_MESHES);
    assert(mesh_load_obj(r,scratch,L"assets\\paving.bmp")==MAX_MESHES);
    assert(from_text(r,scratch,QUAD "f 0 2 3")==MAX_MESHES);
    assert(from_text(r,scratch,QUAD "f 1 2 -5")==MAX_MESHES);
    assert(from_text(r,scratch,QUAD "f 1 2 2")==MAX_MESHES);
    assert(from_text(r,scratch,QUAD "f 1 2 3/1")==MAX_MESHES);
    assert(from_text(r,scratch,QUAD "f 1 2 3//")==MAX_MESHES);
    assert(from_text(r,scratch,QUAD "f 1 2 3 4x")==MAX_MESHES);
    assert(from_text(r,scratch,QUAD "vn 0 0 1\nf 1//1 2//1 3//1")<MAX_MESHES);
    assert(from_text(r,scratch,QUAD "vt nan 0\nf 1/1 2/1 3/1")==MAX_MESHES);
    assert(from_text(r,scratch,QUAD "vn 0 0 0\nf 1//1 2//1 3//1")==MAX_MESHES);
    Arena tiny=*scratch;
    tiny.capacity=tiny.used+64;
    assert(from_text(r,&tiny,QUAD "f 1 2 3")==MAX_MESHES);
    unsigned mesh=from_text(r,scratch,QUAD
        "vt .5 .5\r\nvn 0 0 1\nf -4/1/1 -3/1/1 -2/1/1 -1/1/1 # quad");
    unsigned layer=texture_load(r,L"assets\\paving.bmp");
    assert(mesh<MAX_MESHES && layer<MAX_TEXTURES);
    world_reset(w);
    spawn(w,(Vec3){0});
    w->local[0].position=(Vec3){0,0,2};
    w->mask[0]=POSITION|BOX;
    w->mesh[0]=mesh;
    w->box[0]=(Box){{1,1,1},0,{1,1,1}};
    w->material[0]=(Material){layer,1,.75f};
    unsigned pixel;
    assert(render(r,w,NULL,(Vec3){0}) && renderer_probe(r,&pixel));
    unsigned red=pixel&255,blue=(pixel>>16)&255;
    printf("Imported OBJ + BMP: %08x\n",pixel);
    assert(red>190 && red<225 && blue>red);
    assert(renderer_stats(r).triangles==6);
    test_binary(r,w);
}
