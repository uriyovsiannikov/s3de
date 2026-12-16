#include "../src/assets/decode.h"
#include "s3de.h"
#include <stdio.h>
#include <string.h>
#undef NDEBUG
#include <assert.h>

static void fixture(const char *uri,unsigned offset) {
    char text[1024];
    int n=snprintf(text,sizeof(text),
        "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":42%s}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteLength\":36},{\"buffer\":0,"
        "\"byteOffset\":%u,\"byteLength\":6}],\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":1,\"componentType\":5123,\"count\":3,\"type\":\"SCALAR\"}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":1}]}]}",
        uri,offset);
    assert(n>0 && n<1019);
    while(n%4) text[n++]=' ';
    float xyz[]={-1,-1,0,1,-1,0,0,1,0};
    unsigned short idx[]={0,1,2,0};
    FILE *f=fopen(*uri?"out/triangle.gltf":"out/triangle.glb","wb");
    assert(f);
    unsigned header[]={0x46546c67,2,28+n+44,n,0x4e4f534a};
    if(!*uri) fwrite(header,sizeof(header),1,f);
    fwrite(text,n,1,f);
    if(*uri) {
        fclose(f);
        f=fopen("out/triangle.bin","wb");
        assert(f);
    } else {
        unsigned chunk[]={44,0x004e4942};
        fwrite(chunk,sizeof(chunk),1,f);
    }
    fwrite(xyz,sizeof(xyz),1,f);
    fwrite(idx,sizeof(idx),1,f);
    assert(!fclose(f));
}
void test_gltf(Renderer *r,Arena *scratch) {
    size_t before=scratch->used;
    fixture(",\"uri\":\"triangle.bin\"",36);
    assert(mesh_load_gltf(r,scratch,L"out/triangle.gltf",0)<MAX_MESHES);
    fixture("",36);
    assert(mesh_load_gltf(r,scratch,L"out/triangle.glb",0)<MAX_MESHES);
    assert(mesh_load_gltf(r,scratch,L"out/triangle.glb",1)==MAX_MESHES);
    fixture(",\"uri\":\"data:application/octet-stream;base64,"
            "AACAvwAAgL8AAAAAAACAPwAAgL8AAAAAAAAAAAAAgD8AAAAAAAABAAIA\"",36);
    assert(pack_mesh(scratch,L"out/triangle.gltf",L"out/triangle.s3mesh"));
    assert(mesh_load_binary(r,L"out/triangle.s3mesh")<MAX_MESHES);
    FILE *f=fopen("out/uv.gltf","wb");
    assert(f);
    fputs("{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":42,"
        "\"uri\":\"triangle.bin\"}],\"bufferViews\":[{\"buffer\":0,\"byteLength\":36,"
        "\"byteStride\":12},{\"buffer\":0,\"byteOffset\":36,\"byteLength\":6}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":1,\"componentType\":5121,\"normalized\":true,\"count\":3,\"type\":\"VEC2\"}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"TEXCOORD_0\":1}}]}]}",f);
    assert(!fclose(f));
    Arena temp=*scratch;
    MeshData mesh;
    assert(decode_gltf(&temp,L"out/uv.gltf",0,&mesh));
    assert(mesh.nv==3 && mesh.vertices[1].u==2.f/255.f);
    fixture("",37);
    assert(mesh_load_gltf(r,scratch,L"out/triangle.glb",0)==MAX_MESHES);
    assert(before==scratch->used);
}
