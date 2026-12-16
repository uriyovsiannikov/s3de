#include "decode.h"
#include "s3de/binary.h"
#include "../io/container.h"

bool pack_mesh(Arena *scratch,const wchar_t *obj,const wchar_t *output) {
    if(!scratch || !obj) return false;
    Arena temp=*scratch;
    MeshData m;
    if(!decode_model(&temp,obj,&m) || m.nv>UINT32_MAX/sizeof(MeshVertex) ||
       m.ni>UINT32_MAX/sizeof(unsigned)) return false;
    return write_binary(output,S3_MESH,m.nv,m.ni,
                        (Block){m.vertices,m.nv*sizeof(MeshVertex)},
                        (Block){m.indices,m.ni*sizeof(unsigned)});
}
bool pack_texture(const wchar_t *source,const wchar_t *output) {
    uint32_t pixels[TEX_SIZE*TEX_SIZE];
    if(!source || !decode_image(source,pixels)) return false;
    return write_binary(output,S3_RGBA,TEX_SIZE,TEX_SIZE,
                        (Block){pixels,sizeof(pixels)},(Block){0});
}
