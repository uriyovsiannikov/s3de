#include "../ui/canvas.h"

static bool copy_pixels(Renderer *r,ID3D11Texture2D *source,unsigned *dst,unsigned stride) {
    ID3D11Texture2D *staging=NULL;
    D3D11_TEXTURE2D_DESC t;
    ID3D11Texture2D_GetDesc(source,&t);
    t.Usage=D3D11_USAGE_STAGING;
    t.BindFlags=0;
    t.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    CHECK(DEV(CreateTexture2D,&t,NULL,&staging));
    CTX(CopyResource,(ID3D11Resource*)staging,(ID3D11Resource*)source);
    D3D11_MAPPED_SUBRESOURCE m;
    CHECK(CTX(Map,(ID3D11Resource*)staging,0,D3D11_MAP_READ,0,&m));
    for(unsigned y=0;y<t.Height;y++)
        memcpy(dst+y*stride,(BYTE*)m.pData+y*m.RowPitch,t.Width*4);
    CTX(Unmap,(ID3D11Resource*)staging,0);
    DROP(staging);
    return true;
fail:
    DROP(staging);
    return false;
}
bool snapshot(Editor *e,const wchar_t *file) {
    Renderer *r=e->scene.gpu;
    if(!paint(e) || e->dpi!=96) return false;
    int w=e->width,h=e->height;
    unsigned bytes=w*h*4;
    BITMAPINFOHEADER info={.biSize=40,.biWidth=w,.biHeight=-h,.biPlanes=1,
        .biBitCount=32,.biCompression=BI_RGB,.biSizeImage=bytes};
    BITMAPFILEHEADER header={0x4d42,54+bytes,0,0,54};
    unsigned *pixels=HeapAlloc(GetProcessHeap(),0,bytes);
    if(!pixels) return false;
    Area a=e->viewport;
    bool ok=copy_pixels(r,e->main_canvas->buffer,pixels,w) &&
        (e->page || (r->output_w==(unsigned)a.w && r->output_h==(unsigned)a.h &&
        copy_pixels(r,r->color,pixels+a.y*w+a.x,w)));
    FILE *f=ok?_wfopen(file,L"wb"):NULL;
    ok=f && fwrite(&header,14,1,f) && fwrite(&info,40,1,f) && fwrite(pixels,bytes,1,f);
    if(f) fclose(f);
    HeapFree(GetProcessHeap(),0,pixels);
    return ok;
}
