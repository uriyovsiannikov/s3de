#include "assets.h"
#include "../../src/assets/decode.h"

bool thumbnail(Editor *e,AssetFile *f,int x,int y) {
    if(!f->decoded) {
        wchar_t path[260];
        uint32_t image[TEX_SIZE*TEX_SIZE];
        f->decoded=-1;
        if(!file_join(path,e->scene.root,f->name) || !decode_image(path,image)) return false;
        for(int j=0;j<32;j++) for(int i=0;i<32;i++) {
            uint32_t pixel=image[j*TEX_SIZE/32*TEX_SIZE+i*TEX_SIZE/32];
            f->thumb[j*32+i]=((pixel&255)<<16)|(pixel&0xff00)|((pixel>>16)&255);
        }
        f->decoded=1;
    }
    if(f->decoded<0) return false;
    BITMAPINFO info={.bmiHeader={.biSize=sizeof(BITMAPINFOHEADER),.biWidth=32,.biHeight=-32,
        .biPlanes=1,.biBitCount=32,.biCompression=BI_RGB}};
    StretchDIBits(e->dc,x,y,32,32,0,0,32,32,f->thumb,&info,DIB_RGB_COLORS,SRCCOPY);
    return true;
}
