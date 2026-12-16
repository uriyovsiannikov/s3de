#include "decode.h"

unsigned mesh_load_obj(Renderer *r,Arena *scratch,const wchar_t *path) {
    if(!r || !scratch || !path) return MAX_MESHES;
    Arena temp=*scratch;
    MeshData mesh;
    if(!decode_obj(&temp,path,&mesh)) return MAX_MESHES;
    return mesh_upload(r,mesh.vertices,mesh.nv,mesh.indices,mesh.ni);
}
unsigned texture_load(Renderer *r,const wchar_t *path) {
    uint32_t pixels[TEX_SIZE*TEX_SIZE];
    if(!r || !path || !decode_image(path,pixels)) return MAX_TEXTURES;
    return texture_upload(r,pixels);
}

unsigned mesh_load_gltf(Renderer *r,Arena *scratch,const wchar_t *path,unsigned index) {
    if(!r || !scratch || !path) return MAX_MESHES;
    Arena temp=*scratch;
    MeshData mesh;
    if(!decode_gltf(&temp,path,index,&mesh)) return MAX_MESHES;
    return mesh_upload(r,mesh.vertices,mesh.nv,mesh.indices,mesh.ni);
}
