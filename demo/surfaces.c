#include "scene.h"

static float edge_slope(unsigned texel) {
    if(texel<3) return -.9f;
    if(texel>=TEX_SIZE-3) return .9f;
    return 0;
}
static unsigned encode(float n) {
    return (unsigned)(127.5f*(1+n)+.5f);
}
bool demo_surfaces(Renderer *r,World *w,unsigned floor_id) {
    uint32_t pixels[TEX_SIZE*TEX_SIZE];
    for(unsigned y=0;y<TEX_SIZE;y++) for(unsigned x=0;x<TEX_SIZE;x++) {
        Vec3 n=unit3((Vec3){edge_slope(x),edge_slope(y),1});
        pixels[y*TEX_SIZE+x]=0xff000000u|(encode(n.z)<<16)|(encode(n.y)<<8)|encode(n.x);
    }
    unsigned map=texture_upload(r,pixels);
    if(map==MAX_TEXTURES) return false;
    for(unsigned i=0;i<w->capacity;i++) {
        if(!(w->mask[i]&COLLIDER)) continue;
        if(i==floor_id) w->surface[i]=(Surface){.15f,.52f,map,.7f};
        else if(w->body[i].inverse_mass>0) w->surface[i]=(Surface){.8f,.3f,map,1};
        else {
            float metal=i%5==0?.72f:.2f;
            w->surface[i]=(Surface){metal,.26f+.08f*(i%4),map,.75f};
        }
    }
    return true;
}
