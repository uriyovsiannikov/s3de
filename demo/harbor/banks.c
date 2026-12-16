#include "harbor.h"
static float noise(unsigned *s) {
    *s=*s*1664525u+1013904223u;
    return (*s>>8)/16777216.f;
}
bool harbor_banks(Harbor *h) {
    Placement stones[800],grass[2400];
    unsigned n=0,m=0,seed=734;
    for(int i=0;i<3200;i++) {
        float x=17+22*noise(&seed),z=18+63*noise(&seed);
        if(x>30 && z<48) continue;
        LandSample s=regions_sample(h->land,x,z);
        if(s.height<-.7f || s.height>5) continue;
        float size=.36f+1.1f*noise(&seed);
        if(n<800 && i%4==0) stones[n++]=(Placement){{x,s.height-.22f,z},size,
            vscale((Vec3){.12f,.134f,.146f},.6f+.8f*noise(&seed)),noise(&seed)*6.28f};
        if(m<2400 && s.height>0) grass[m++]=(Placement){{x,s.height-.36f,z},size,
            vscale((Vec3){.27f,.34f,.09f},.4f+.9f*noise(&seed)),noise(&seed)*6.28f};
    }
    GlobalPoint base=regions_origin(h->land);
    Vec3 shift={-(float)base.x,0,-(float)base.z};
    for(unsigned i=0;i<n;i++) stones[i].position=vadd(stones[i].position,shift);
    for(unsigned i=0;i<m;i++) grass[i].position=vadd(grass[i].position,shift);
    MeshVertex stone[]={{{0,.73f,0},{0,1,0},1,0},{{-1,0,0},{-1,0,0},1,0},
        {{0,0,-.8f},{0,0,-1},1,0},{{1,0,0},{1,0,0},1,0},{{0,0,.8f},{0,0,1},1,0},
        {{0,-.86f,0},{0,-1,0},1,0}};
    unsigned rock[]={0,2,1,0,3,2,0,4,3,0,1,4,5,1,2,5,2,3,5,3,4,5,4,1};
    MeshVertex blades[9];
    unsigned indices[18];
    for(int i=0;i<3;i++) {
        float x=(i-1)*.14f;
        blades[i*3]=(MeshVertex){{x-.06f,0,0},{0,1,0},.52f,0};
        blades[i*3+1]=(MeshVertex){{x+.06f,0,0},{0,1,0},.52f,0};
        blades[i*3+2]=(MeshVertex){{x*2,i==1?1.18f:.86f,0},{0,1,0},1,.48f};
        for(int k=0;k<6;k++) indices[i*6+k]=i*3+(k<3?k:5-k);
    }
    return population_set(h->gpu,1,stone,6,rock,24,stones,n) &&
        population_set(h->gpu,2,blades,9,indices,18,grass,m) && population_foliage(h->gpu,2,true);
}
