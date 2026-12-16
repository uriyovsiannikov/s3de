#include "s3de/population.h"
#include <stdio.h>
#include <string.h>

// The bands carry a vertical lighting gradient for the population shader.
bool cook_pine(void) {
    enum { SIDES=16, ROWS=10 };
    static const float height[]={0,1.35f,1.35f,3,2.7f,4.35f,4,5.55f,5.1f,6.6f};
    static const float radius[]={.19f,.17f,1.55f,.5f,1.23f,.32f,.92f,.21f,.66f,.016f};
    MeshVertex v[ROWS*SIDES];
    unsigned idx[6*(ROWS-1)*SIDES],n=0;
    for(unsigned j=0;j<ROWS;j++) for(unsigned i=0;i<SIDES;i++) {
        float a=i*6.2831853f/SIDES;
        float x=cosf(a),z=sinf(a),r=radius[j]*(i%2?.91f:1);
        unsigned k=j*SIDES+i,next=j*SIDES+(i+1)%SIDES;
        v[k]=(MeshVertex){{r*x,height[j],r*z},unit3((Vec3){x,j<2?0:.57f,z}),
                          .36f+.09f*j,0};
        if(j+1<ROWS) {
            unsigned tri[]={k,k+SIDES,next,next,k+SIDES,next+SIDES};
            memcpy(idx+n,tri,sizeof(tri));
            n+=6;
        }
    }
    return geometry_cook(L"out/assets/pine.s3geo",v,ROWS*SIDES,idx,n);
}
