#include "../dx11/internal.h"
#include <initguid.h>
#include <d2d1.h>
#include <dwrite.h>

struct UI {
    ID2D1Factory *factory;
    IDWriteFactory *write;
    IDWriteTextFormat *fonts[2];
    ID2D1RenderTarget *target;
    ID2D1SolidColorBrush *brush;
};
void ui_overlay(Renderer *r,Overlay fn,void *context,unsigned dpi) {
    r->overlay=fn;
    r->ui_context=context;
    r->dpi=dpi?dpi:96;
}
void ui_release(Renderer *r,bool shutdown) {
    UI *u=r->ui;
    if(!u) return;
    if(u->brush) IUnknown_Release((IUnknown*)u->brush);
    if(u->target) IUnknown_Release((IUnknown*)u->target);
    u->brush=NULL;
    u->target=NULL;
    if(!shutdown) return;
    DROP(u->fonts[0]); DROP(u->fonts[1]);
    DROP(u->write);
    if(u->factory) IUnknown_Release((IUnknown*)u->factory);
    HeapFree(GetProcessHeap(),0,u);
    r->ui=NULL;
}
static bool init(Renderer *r) {
    UI *u=r->ui=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(UI));
    if(!u) return false;
    CHECK(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,&IID_ID2D1Factory,NULL,(void**)&u->factory));
    CHECK(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,&IID_IDWriteFactory,(IUnknown**)&u->write));
    for(unsigned i=0;i<2;i++) {
        CHECK(IDWriteFactory_CreateTextFormat(u->write,L"Segoe UI",NULL,
              i?DWRITE_FONT_WEIGHT_BOLD:DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,
              DWRITE_FONT_STRETCH_NORMAL,i?18:14,L"ru-RU",&u->fonts[i]));
        CHECK(IDWriteTextFormat_SetWordWrapping(u->fonts[i],DWRITE_WORD_WRAPPING_NO_WRAP));
        CHECK(IDWriteTextFormat_SetParagraphAlignment(u->fonts[i],DWRITE_PARAGRAPH_ALIGNMENT_CENTER));
    }
    return true;
fail:
    ui_release(r,true);
    return false;
}
bool ui_draw(Renderer *r) {
    if(!r->ui && !init(r)) return false;
    UI *u=r->ui;
    IDXGISurface *surface=NULL;
    CTX(OMSetRenderTargets,0,NULL,NULL);
    if(!u->target) {
        D2D1_RENDER_TARGET_PROPERTIES p={.pixelFormat={DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE}};
        CHECK(ID3D11Texture2D_QueryInterface(r->color,&IID_IDXGISurface,(void**)&surface));
        CHECK(ID2D1Factory_CreateDxgiSurfaceRenderTarget(u->factory,surface,&p,&u->target));
        DROP(surface);
        D2D1_COLOR_F white={1,1,1,1};
        CHECK(ID2D1RenderTarget_CreateSolidColorBrush(u->target,&white,NULL,&u->brush));
    }
    ID2D1RenderTarget_SetDpi(u->target,r->dpi,r->dpi);
    ID2D1RenderTarget_BeginDraw(u->target);
    r->overlay(u,r->ui_context,r->output_w*96.f/r->dpi,r->output_h*96.f/r->dpi);
    HRESULT hr=ID2D1RenderTarget_EndDraw(u->target,NULL,NULL);
    if(SUCCEEDED(hr)) return true;
    ui_release(r,false);
    return hr==D2DERR_RECREATE_TARGET;
fail:
    DROP(surface);
    ui_release(r,false);
    return false;
}
static ID2D1Brush *ink(UI *u,unsigned c) {
    D2D1_COLOR_F color={((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,(c>>24)/255.f};
    ID2D1SolidColorBrush_SetColor(u->brush,&color);
    return (ID2D1Brush*)u->brush;
}
void ui_fill(UI *u,Rect b,unsigned c) {
    D2D1_RECT_F rect={b.x,b.y,b.x+b.w,b.y+b.h};
    ID2D1RenderTarget_FillRectangle(u->target,&rect,ink(u,c));
}
void ui_text(UI *u,Rect b,const wchar_t *s,unsigned c,bool heading) {
    D2D1_RECT_F rect={b.x,b.y,b.x+b.w,b.y+b.h};
    ID2D1RenderTarget_DrawText(u->target,s,(UINT32)wcslen(s),u->fonts[heading],&rect,ink(u,c),
                             D2D1_DRAW_TEXT_OPTIONS_CLIP,DWRITE_MEASURING_MODE_NATURAL);
}

void ui_line(UI *u,float x,float y,float ex,float ey,unsigned c,float width) {
    D2D1_POINT_2F a={x,y},b={ex,ey};
    ID2D1RenderTarget_DrawLine(u->target,a,b,ink(u,c),width,NULL);
}
void ui_circle(UI *u,float x,float y,float radius,unsigned c,float width) {
    D2D1_ELLIPSE shape={{x,y},radius,radius};
    ID2D1RenderTarget_DrawEllipse(u->target,&shape,ink(u,c),width,NULL);
}
