#include "foliage.h"

static void triangle(Shape *s,Vec3 a,Vec3 b,Vec3 c,float shade,float flexibility) {
    Vec3 n=unit3(cross3(vadd(b,vscale(a,-1)),vadd(c,vscale(a,-1))));
    Vec3 pts[]={a,b,c};
    for(unsigned i=0;i<3;i++) {
        unsigned j=s->count++;
        float y=fmaxf(0,pts[i].y);
        float light=shade*(flexibility>.2f?.34f+.84f*y:.88f+.22f*y);
        s->v[j]=(MeshVertex){pts[i],n,light,flexibility*y*y};
        s->indices[j]=j;
    }
}
static Vec3 rim(unsigned layer,unsigned j) {
    float a=j*.62831853f+layer*.69f;
    float r=layer?.251f-.032f*layer:.036f;
    float y=layer?.1f+.124f*layer:0;
    if(layer && j%2) { r*=.68f; y+=.061f; }
    r*=.93f+.13f*valley_random(layer,j,142);
    return (Vec3){cosf(a)*r,y,sinf(a)*r};
}
void fir(Shape *s) {
    for(unsigned layer=0;layer<6;layer++) {
        Vec3 tip={0,layer?.61f+.082f*layer:.84f,0};
        for(unsigned j=0;j<10;j++) {
            float shade=layer?.34f+.136f*layer+.11f*valley_random(j,layer,74):.21f;
            triangle(s,rim(layer,j),tip,rim(layer,(j+1)%10),shade,.15f);
        }
    }
}
static void blade(Shape *s,Vec3 a,Vec3 b,Vec3 c,float shade) {
    triangle(s,a,b,c,shade,.24f);
    triangle(s,b,a,c,shade,.24f);
}
void tuft(Shape *s) {
    for(int i=0;i<5;i++) {
        float a=i*2.39996f,x=cosf(a),z=sinf(a);
        float h=.62f+.37f*valley_random(i,4,91);
        Vec3 foot={x*.155f,0,z*.155f},mid={x*.235f,h*.58f,z*.235f};
        Vec3 tip={x*.41f,h,z*.41f},width={z*.056f,0,-x*.056f};
        Vec3 l=vadd(foot,width),r=vadd(foot,vscale(width,-1));
        Vec3 u=vadd(mid,vscale(width,.67f)),v=vadd(mid,vscale(width,-.67f));
        float shade=.86f+.23f*valley_random(i,22,9);
        blade(s,l,r,u,shade);
        blade(s,u,r,v,shade);
        blade(s,u,v,tip,shade);
    }
}
