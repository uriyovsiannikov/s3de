#include "../../src/dx11/internal.h"
#include "../ui/ui.h"
bool snapshot(Editor *e,const wchar_t *file) {
    Renderer *r=e->scene.gpu;
    int w=e->width,h=e->height;
    unsigned bytes=w*h*4;
    BITMAPINFO info={.bmiHeader={.biSize=40,.biWidth=w,.biHeight=-h,.biPlanes=1,
        .biBitCount=32,.biCompression=BI_RGB,.biSizeImage=bytes}};
    void *pixels=NULL;
    HDC dc=CreateCompatibleDC(NULL);
    HBITMAP image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,NULL,0);
    HGDIOBJ old=SelectObject(dc,image);
    paint(e,dc);
    GdiFlush();
    bool ok=false;
    ID3D11Texture2D *staging=NULL;
    D3D11_TEXTURE2D_DESC t;
    ID3D11Texture2D_GetDesc(r->color,&t);
    t.Usage=D3D11_USAGE_STAGING;
    t.BindFlags=0;
    t.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    CHECK(DEV(CreateTexture2D,&t,NULL,&staging));
    CTX(CopyResource,(ID3D11Resource*)staging,(ID3D11Resource*)r->color);
    D3D11_MAPPED_SUBRESOURCE m;
    CHECK(CTX(Map,(ID3D11Resource*)staging,0,D3D11_MAP_READ,0,&m));
    Area a=e->viewport;
    for(int y=0;y<a.h;y++)
        memcpy((unsigned*)pixels+(a.y+y)*w+a.x,(unsigned char*)m.pData+y*m.RowPitch,a.w*4);
    CTX(Unmap,(ID3D11Resource*)staging,0);
    BITMAPFILEHEADER header={0x4d42,54+bytes,0,0,54};
    FILE *f=_wfopen(file,L"wb");
    if(f) {
        ok=fwrite(&header,14,1,f) && fwrite(&info.bmiHeader,40,1,f) && fwrite(pixels,bytes,1,f);
        fclose(f);
    }
fail:
    DROP(staging);
    SelectObject(dc,old);
    DeleteObject(image);
    DeleteDC(dc);
    return ok;
}
