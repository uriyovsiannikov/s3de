#include "harbor.h"
bool harbor_wood(Harbor *h) {
    enum { SIDE=1024 };
    Arena a;
    if(!arena_init(&a,SIDE*SIDE*4)) return false;
    uint32_t *rgba=TAKE(&a,uint32_t,SIDE*SIDE);
    unsigned seed=891;
    for(unsigned y=0;y<SIDE;y++) for(unsigned x=0;x<SIDE;x++) {
        seed=1664525u*seed+1013904223u;
        float u=x*.006135923f,v=y*.006135923f;
        float grain=sinf(v*56+4*sinf(u*2+v*5)+1.2f*sinf(u+v*18));
        unsigned tone=123+(int)(grain*16)+(seed>>27);
        if(y%128<4) tone=50;
        rgba[y*SIDE+x]=tone|((tone*63/100)<<8)|((tone*35/100)<<16)|(tone<<24);
    }
    bool ok=material_maps(h->gpu,SIDE,1,rgba);
    h->wood=texture_upload(h->gpu,rgba);
    arena_free(&a);
    MaterialDetail oak={.base=1,.height=.009f,.coat=.3f,.coat_roughness=.38f,.anisotropy=.34f};
    return ok && material_detail(h->gpu,h->wood,oak);
}
