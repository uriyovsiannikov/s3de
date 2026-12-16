#include "s3de/stage.h"
#include <string.h>
unsigned stream_mesh(Renderer *,const MeshVertex *,unsigned,const unsigned *,unsigned);
bool stream_update(Renderer *,unsigned,const MeshVertex *,unsigned,unsigned);

bool stage_terrain(Stage *s,const float *height) {
    if(s->terrain_mesh && !memcmp(height,s->baked,sizeof(s->baked))) return true;
    enum { N=TILE_SIDE, COUNT=N*N };
    MeshVertex v[COUNT];
    unsigned idx[6*(N-1)*(N-1)],count=0;
    for(unsigned z=0;z<N;z++) for(unsigned x=0;x<N;x++) {
        unsigned i=z*N+x;
        float dx=height[i-(x>0)]-height[i+(x<N-1)];
        float dz=height[i-N*(z>0)]-height[i+N*(z<N-1)];
        v[i]=(MeshVertex){{(float)x-8,height[i],(float)z-8},unit3((Vec3){dx,2,dz}),x/4.f,z/4.f};
        if(x && z) {
            unsigned tri[]={i-N-1,i-1,i-N,i-N,i-1,i};
            memcpy(idx+count,tri,sizeof(tri));
            count+=6;
        }
    }
    if(!s->terrain_mesh) {
        unsigned id=stream_mesh(s->gpu,v,COUNT,idx,count);
        if(id>=MAX_MESHES) return false;
        s->terrain_mesh=id;
    } else if(!stream_update(s->gpu,s->terrain_mesh,v,COUNT,count)) return false;
    memcpy(s->baked,height,sizeof(s->baked));
    return true;
}
