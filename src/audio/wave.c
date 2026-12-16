#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/audio.h"
#include "../io/mount.h"
#include <string.h>

static unsigned read16(const unsigned char *p) { return p[0]+256u*p[1]; }
static unsigned read32(const unsigned char *p) { return read16(p)+(read16(p+2)<<16); }

bool wave_decode(Wave *out,const void *src,size_t bytes) {
    const unsigned char *p=src;
    if(!out || !p || bytes<12 || memcmp(p,"RIFF",4) || memcmp(p+8,"WAVE",4)) return false;
    size_t end=8ull+read32(p+4);
    if(end>bytes) return false;
    Wave w={0};
    unsigned size=0;
    for(size_t i=12;i+8<=end;) {
        const unsigned char *chunk=p+i;
        unsigned n=read32(chunk+4);
        i+=8;
        if(n>end-i) return false;
        if(!memcmp(chunk,"fmt ",4)) {
            if(n<16) return false;
            unsigned type=read16(p+i);
            w.channels=read16(p+i+2);
            w.rate=read32(p+i+4);
            w.bits=read16(p+i+14);
            w.floating=type==3;
            if((type!=1 && !w.floating) || w.channels<1 || w.channels>2 ||
               !w.rate || w.rate>384000 || (w.floating && w.bits!=32) ||
               !w.bits || w.bits>32 || w.bits%8 || read16(p+i+12)!=w.channels*w.bits/8) return false;
        } else if(!memcmp(chunk,"data",4)) {
            w.data=p+i;
            size=n;
        }
        i+=(size_t)n+(n&1);
    }
    unsigned stride=w.channels*w.bits/8;
    if(!stride || !size || size%stride) return false;
    w.frames=size/stride;
    *out=w;
    return true;
}
float wave_sample(const Wave *w,unsigned frame,unsigned channel) {
    if(!w || frame>=w->frames || channel>=w->channels) return 0;
    const unsigned char *p=w->data+((size_t)frame*w->channels+channel)*(w->bits/8);
    if(w->floating) {
        float sample;
        memcpy(&sample,p,sizeof(sample));
        return isfinite(sample)?fmaxf(-1,fminf(1,sample)):0;
    }
    if(w->bits==8) return (p[0]-128)/128.f;
    if(w->bits==16) return (int16_t)read16(p)/32768.f;
    if(w->bits==24) return ((int)read16(p)+(int8_t)p[2]*65536)/8388608.f;
    return (int32_t)read32(p)/2147483648.f;
}
bool wave_open(Wave *out,const wchar_t *path) {
    if(!path || !out) return false;
    size_t bytes;
    const void *member=project_member(path,&bytes);
    if(member) return wave_decode(out,member,bytes);
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size;
    HANDLE map=NULL;
    if(GetFileSizeEx(f,&size) && size.QuadPart>=12)
        map=CreateFileMappingW(f,NULL,PAGE_READONLY,0,0,NULL);
    CloseHandle(f);
    if(!map) return false;
    const void *data=MapViewOfFile(map,FILE_MAP_READ,0,0,0);
    CloseHandle(map);
    if(!data) return false;
    if(!wave_decode(out,data,size.QuadPart)) { UnmapViewOfFile(data); return false; }
    out->mapping=data;
    return true;
}
void wave_close(Wave *w) {
    if(w->mapping) UnmapViewOfFile(w->mapping);
    *w=(Wave){0};
}
