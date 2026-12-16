#include "internal.h"

bool create_box(Renderer *r) {
    MeshVertex v[24];
    unsigned indices[36];
    const unsigned order[]={0,1,2,0,2,3};
    for(unsigned f=0;f<6;f++) {
        Vec3 n=vscale((Vec3){f/2==0,f/2==1,f/2==2},f%2?1:-1);
        Vec3 t={fabsf(n.y),fabsf(n.z),fabsf(n.x)};
        for(unsigned j=0;j<4;j++) {
            float u=j==1 || j==2, y=j>=2;
            Vec3 p=vadd(n,vadd(vscale(t,2*u-1),vscale(cross3(n,t),2*y-1)));
            v[4*f+j]=(MeshVertex){p,n,u,1-y};
        }
        for(unsigned j=0;j<6;j++) indices[6*f+j]=4*f+order[j];
    }
    return mesh_upload(r,v,24,indices,36)==0;
}
