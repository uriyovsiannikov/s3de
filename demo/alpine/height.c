#include "alpine.h"

float valley_random(int x,int z,unsigned seed) {
    unsigned h=(unsigned)x*0x8da6b343u^(unsigned)z*0xd8163841u^seed;
    h=(h^(h>>16))*0x7feb352du;
    h=(h^(h>>15))*0x846ca68bu;
    return (h^(h>>16))*(1.f/4294967296.f);
}
static float smooth(float u) {
    u=fminf(1,fmaxf(0,u));
    return u*u*(3-2*u);
}
static float noise(float x,float z,unsigned seed) {
    int a=(int)floorf(x),b=(int)floorf(z);
    float u=smooth(x-a),v=smooth(z-b);
    float l=valley_random(a,b,seed)*(1-u)+valley_random(a+1,b,seed)*u;
    float r=valley_random(a,b+1,seed)*(1-u)+valley_random(a+1,b+1,seed)*u;
    return l*(1-v)+r*v;
}
float alpine_height(float x,float z,void *context) {
    unsigned seed=*(unsigned*)context;
    float u=x*.012f,v=z*.012f;
    float ridge=0,amplitude=1;
    for(unsigned i=0;i<6;i++) {
        float a=1-fabsf(noise(u,v,seed+i)*2-1);
        ridge+=a*a*amplitude;
        amplitude*=.49f;
        float old=u;
        u=u*1.71f-v*1.13f;
        v=v*1.71f+old*1.13f;
    }
    float d=hypotf(x*1.29f,z-28)+12*noise(x*.04f,z*.04f,seed);
    float mountains=smooth((d-67)/142);
    float h=(d-62)*.29f+ridge*3-2;
    h=fminf(h,14)+mountains*(15+ridge*58);
    float island=hypotf((x-21)*.72f,z-4);
    h=fmaxf(h,4.2f-.035f*island*island+.26f*ridge);
    float shore=smooth((island-7)/6);
    return 4.3f*(1-shore)+shore*h;
}
