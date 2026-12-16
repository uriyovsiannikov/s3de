#include "s3de/material.h"
#include "../io/container.h"
enum { MATERIAL_TYPE=11 };
bool detail_valid(MaterialDetail d,unsigned n) {
    return d.base<=n && d.normal<=n && d.orm<=n && d.rock<=n &&
        d.height>=0 && d.height<=.25f && (!d.height || d.base) &&
        d.world_scale>=0 && d.world_scale<=10000 &&
        d.coat>=0 && d.coat<=1 && d.coat_roughness>=0 && d.coat_roughness<=1 &&
        fabsf(d.anisotropy)<=1 && d.subsurface>=0 && d.subsurface<=1 &&
        d.slope>=0 && d.slope<=1 && d.blend>=0 && d.blend<=1;
}
bool material_save(const wchar_t *path,MaterialDetail detail) {
    return detail_valid(detail,MAX_TEXTURES) && write_binary(path,MATERIAL_TYPE,1,1,
        (Block){&detail,sizeof(detail)},(Block){0});
}
bool material_load(const wchar_t *path,MaterialDetail *out) {
    if(!out) return false;
    const Header *h=map_binary(path,MATERIAL_TYPE);
    if(!h) return false;
    const MaterialDetail *d=(const MaterialDetail*)(h+1);
    bool ok=h->count==1 && h->extra==1 && h->bytes==sizeof(*d) && detail_valid(*d,MAX_TEXTURES);
    if(ok) *out=*d;
    close_binary(h);
    return ok;
}
