#include "decode.h"
#include "s3de/binary.h"
#include "../io/container.h"

_Static_assert(sizeof(MeshVertex)==32 && sizeof(unsigned)==4,"Mesh v1 layout");

unsigned mesh_load_binary(Renderer *r,const wchar_t *path) {
    if(!r) return MAX_MESHES;
    const Header *h=map_binary(path,S3_MESH);
    if(!h) return MAX_MESHES;
    unsigned id=MAX_MESHES;
    size_t size=h->count*sizeof(MeshVertex)+h->extra*sizeof(unsigned);
    if(size==h->bytes) {
        const MeshVertex *vertices=(const MeshVertex*)(h+1);
        const unsigned *indices=(const unsigned*)(vertices+h->count);
        id=mesh_upload(r,vertices,h->count,indices,h->extra);
    }
    close_binary(h);
    return id;
}
unsigned texture_load_binary(Renderer *r,const wchar_t *path) {
    if(!r) return MAX_TEXTURES;
    const Header *h=map_binary(path,S3_RGBA);
    if(!h) return MAX_TEXTURES;
    unsigned layer=MAX_TEXTURES;
    if(h->count==TEX_SIZE && h->extra==TEX_SIZE && h->bytes==TEX_SIZE*TEX_SIZE*4)
        layer=texture_upload(r,(const uint32_t*)(h+1));
    close_binary(h);
    return layer;
}

bool decode_binary(const void *blob,size_t bytes,bool mesh,Decoded *result) {
    const Header *h=blob;
    if(!valid_binary(h,bytes,mesh?S3_MESH:S3_RGBA)) return false;
    if(mesh) {
        size_t size=h->count*sizeof(MeshVertex)+h->extra*sizeof(unsigned);
        if(size!=h->bytes || !h->count || !h->extra || h->extra%3) return false;
        const MeshVertex *v=(const MeshVertex*)(h+1);
        result->mesh=(MeshData){v,(const unsigned*)(v+h->count),h->count,h->extra};
    } else {
        if(h->count!=TEX_SIZE || h->extra!=TEX_SIZE || h->bytes!=TEX_SIZE*TEX_SIZE*4) return false;
        result->pixels=(const uint32_t*)(h+1);
    }
    return true;
}
