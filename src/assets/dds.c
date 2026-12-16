#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dxgiformat.h>
#include "dds.h"

static unsigned legacy(unsigned code) {
    switch(code) {
    case 0x31545844: return DXGI_FORMAT_BC1_UNORM;
    case 0x33545844: return DXGI_FORMAT_BC2_UNORM;
    case 0x35545844: return DXGI_FORMAT_BC3_UNORM;
    case 0x31495441: case 0x55344342: return DXGI_FORMAT_BC4_UNORM;
    case 0x32495441: case 0x55354342: return DXGI_FORMAT_BC5_UNORM;
    case 0x53344342: return DXGI_FORMAT_BC4_SNORM;
    case 0x53354342: return DXGI_FORMAT_BC5_SNORM;
    default: return 0;
    }
}
bool dds_view(const void *bytes,size_t size,Dds *out) {
    unsigned h[37]={0};
    if(!bytes || size<128) return false;
    memcpy(h,bytes,size<148?128:148);
    if(h[0]!=0x20534444 || h[1]!=124 || h[19]!=32 || !(h[20]&4) || h[28]) return false;
    unsigned w=h[4],height=h[3],levels=h[7]?h[7]:1;
    if(!w || w>16384 || !height || height>16384 || levels>15) return false;
    unsigned offset=128,format=legacy(h[21]);
    if(h[21]==0x30315844) {
        if(size<148 || h[33]!=3 || (h[34]&4) || h[35]!=1) return false;
        format=h[32]; offset=148;
    }
    // Preserve encoded colour values. The material shader decodes albedo.
    if(format==72 || format==75 || format==78 || format==99) format--;
    if(format!=71 && format!=74 && format!=77 && format!=80 && format!=81 &&
       format!=83 && format!=84 && format!=95 && format!=96 && format!=98) return false;
    unsigned block=format==71 || format==80 || format==81?8:16;
    *out=(Dds){0};
    for(unsigned i=0;i<levels;i++) {
        unsigned pitch=((w+3)/4)*block;
        size_t length=(size_t)pitch*((height+3)/4);
        if(offset>size || length>size-offset) return false;
        if(!i || w>=TEX_SIZE || height>=TEX_SIZE) {
            out->count=0;
            out->pixels=(const unsigned char*)bytes+offset;
            out->width=w; out->height=height; out->pitch=pitch; out->format=format;
        }
        unsigned j=out->count++;
        out->levels[j].pixels=(const unsigned char*)bytes+offset;
        out->levels[j].width=w;
        out->levels[j].height=height;
        out->levels[j].pitch=pitch;
        offset+=(unsigned)length;
        if(w==1 && height==1 && i+1<levels) return false;
        if(w>1) w/=2;
        if(height>1) height/=2;
    }
    return true;
}
bool dds_open(const wchar_t *path,Dds *out) {
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);
    if(f==INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size;
    HANDLE map=NULL;
    if(GetFileSizeEx(f,&size) && size.QuadPart>=128 && size.QuadPart<=UINT32_MAX)
        map=CreateFileMappingW(f,NULL,PAGE_READONLY,0,0,NULL);
    CloseHandle(f);
    if(!map) return false;
    const void *base=MapViewOfFile(map,FILE_MAP_READ,0,0,0);
    CloseHandle(map);
    if(!base) return false;
    if(!dds_view(base,size.LowPart,out)) { UnmapViewOfFile(base); return false; }
    out->base=base;
    return true;
}
void dds_close(Dds *d) {
    if(d->base) UnmapViewOfFile(d->base);
    *d=(Dds){0};
}
