#include "canvas.h"

static void release_target(Canvas *c) {
    FREE_UI(c->brush); FREE_UI(c->target); DROP(c->buffer);
}
void canvas_free(Canvas *c) {
    if(!c) return;
    release_target(c);
    DROP(c->swap);
    for(int i=0;i<4;i++) DROP(c->faces[i]);
    DROP(c->text); FREE_UI(c->factory);
    HeapFree(GetProcessHeap(),0,c);
}
Canvas *canvas_create(Editor *e,HWND win) {
    Canvas *c=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*c));
    if(!c) return NULL;
    IDXGIFactory *factory=NULL;
    IDXGIDevice *device=NULL;
    IDXGIAdapter *adapter=NULL;
    Renderer *r=e->scene.gpu;
    if(win) {
        CHECK(ID3D11Device_QueryInterface(r->d,&IID_IDXGIDevice,(void**)&device));
        CHECK(IDXGIDevice_GetAdapter(device,&adapter));
        CHECK(IDXGIAdapter_GetParent(adapter,&IID_IDXGIFactory,(void**)&factory));
        DXGI_SWAP_CHAIN_DESC sc={.BufferDesc={.Format=DXGI_FORMAT_B8G8R8A8_UNORM},
            .SampleDesc.Count=1,.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT,
            .BufferCount=1,.OutputWindow=win,.Windowed=TRUE,.SwapEffect=DXGI_SWAP_EFFECT_DISCARD};
        CHECK(IDXGIFactory_CreateSwapChain(factory,(IUnknown*)r->d,&sc,&c->swap));
        IDXGIFactory_MakeWindowAssociation(factory,win,DXGI_MWA_NO_ALT_ENTER);
        DROP(factory); DROP(adapter); DROP(device);
    }
    CHECK(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,&IID_ID2D1Factory,NULL,(void**)&c->factory));
    CHECK(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,&IID_IDWriteFactory,(IUnknown**)&c->text));
    const float sizes[]={13.5f,13.5f,12,22};
    for(int i=0;i<4;i++) {
        CHECK(IDWriteFactory_CreateTextFormat(c->text,L"Segoe UI",NULL,i==1 || i==3?
            DWRITE_FONT_WEIGHT_SEMI_BOLD:DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,sizes[i],L"ru-RU",c->faces+i));
        CHECK(IDWriteTextFormat_SetWordWrapping(c->faces[i],DWRITE_WORD_WRAPPING_NO_WRAP));
        CHECK(IDWriteTextFormat_SetParagraphAlignment(c->faces[i],DWRITE_PARAGRAPH_ALIGNMENT_CENTER));
    }
    return c;
fail:
    DROP(factory); DROP(adapter); DROP(device);
    canvas_free(c);
    return NULL;
}
bool canvas_begin(Editor *e,Canvas *c,int w,int h) {
    if(!c || w<=0 || h<=0) return false;
    Renderer *r=e->scene.gpu;
    IDXGISurface *surface=NULL;
    if(!c->target || c->w!=w || c->h!=h) {
        release_target(c);
        if(c->swap) {
            CHECK(IDXGISwapChain_ResizeBuffers(c->swap,0,w,h,DXGI_FORMAT_UNKNOWN,0));
            CHECK(IDXGISwapChain_GetBuffer(c->swap,0,&IID_ID3D11Texture2D,(void**)&c->buffer));
        } else {
            D3D11_TEXTURE2D_DESC t={.Width=w,.Height=h,.ArraySize=1,.MipLevels=1,.SampleDesc.Count=1,
                .Format=DXGI_FORMAT_B8G8R8A8_UNORM,.BindFlags=D3D11_BIND_RENDER_TARGET};
            CHECK(DEV(CreateTexture2D,&t,NULL,&c->buffer));
        }
        CHECK(ID3D11Texture2D_QueryInterface(c->buffer,&IID_IDXGISurface,(void**)&surface));
        D2D1_RENDER_TARGET_PROPERTIES prop={.pixelFormat={DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE}};
        CHECK(ID2D1Factory_CreateDxgiSurfaceRenderTarget(c->factory,surface,&prop,&c->target));
        DROP(surface);
        D2D1_COLOR_F white={1,1,1,1};
        CHECK(ID2D1RenderTarget_CreateSolidColorBrush(c->target,&white,NULL,&c->brush));
        c->w=w; c->h=h;
    }
    e->canvas=c;
    ID2D1RenderTarget_SetDpi(c->target,e->dpi,e->dpi);
    ID2D1RenderTarget_BeginDraw(c->target);
    return true;
fail:
    DROP(surface); release_target(c);
    return false;
}
bool canvas_end(Editor *e) {
    Canvas *c=e->canvas;
    e->canvas=NULL;
    HRESULT hr=ID2D1RenderTarget_EndDraw(c->target,NULL,NULL);
    if(FAILED(hr)) { release_target(c); return false; }
    return !c->swap || SUCCEEDED(IDXGISwapChain_Present(c->swap,0,0));
}
