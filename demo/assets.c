#include "scene.h"

bool demo_assets(Renderer *r,World *w,const unsigned ids[LAMPS],unsigned floor_id) {
    MeshVertex v[6]={0};
    const Vec3 points[]={{0,1,0},{0,-1,0},{1,0,0},{0,0,1},{-1,0,0},{0,0,-1}};
    for(unsigned i=0;i<6;i++) v[i].position=v[i].normal=points[i];
    const unsigned indices[]={0,3,2, 0,4,3, 0,5,4, 0,2,5,
                              1,2,3, 1,3,4, 1,4,5, 1,5,2};
    unsigned id=mesh_upload(r,v,6,indices,24);
    if(id==MAX_MESHES) return false;
    for(unsigned i=0;i<LAMPS;i++) {
        w->mesh[ids[i]]=id;
        w->box[ids[i]].size=(Vec3){.28f,.48f,.28f};
        w->material[ids[i]].emission=1.5f;
    }
    uint32_t pixels[TEX_SIZE*TEX_SIZE];
    for(unsigned y=0;y<TEX_SIZE;y++) for(unsigned x=0;x<TEX_SIZE;x++) {
        unsigned value=(x<2 || y<2)?80:195+((x*13+y*7)%21);
        pixels[y*TEX_SIZE+x]=0xff000000u|value*0x010101u;
    }
    unsigned layer=texture_upload(r,pixels);
    if(layer==MAX_TEXTURES) return false;
    w->material[floor_id]=(Material){layer,32,0};
    return true;
}
