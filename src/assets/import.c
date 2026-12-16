#include "dds.h"
#include <wchar.h>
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
    if(!r || !path) return MAX_TEXTURES;
    const wchar_t *ext=wcsrchr(path,L'.');
    if(ext && !_wcsicmp(ext,L".dds")) {
        Dds image={0};
        if(!dds_open(path,&image)) return MAX_TEXTURES;
        unsigned slot=dds_upload(r,&image,0);
        dds_close(&image);
        return slot;
    }
    if(!decode_image(path,pixels)) return MAX_TEXTURES;
    return texture_upload(r,pixels);
}

unsigned mesh_load_gltf(Renderer *r,Arena *scratch,const wchar_t *path,unsigned index) {
    if(!r || !scratch || !path) return MAX_MESHES;
    Arena temp=*scratch;
    MeshData mesh;
    if(!decode_gltf(&temp,path,index,&mesh)) return MAX_MESHES;
    return mesh_upload(r,mesh.vertices,mesh.nv,mesh.indices,mesh.ni);
}
