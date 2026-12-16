#pragma once
#include "../../src/dx11/internal.h"
#include <d2d1.h>
#include <dwrite.h>
#include "ui.h"

typedef struct Canvas {
    ID2D1Factory *factory;
    IDWriteFactory *text;
    IDWriteTextFormat *faces[4];
    IDXGISwapChain *swap;
    ID3D11Texture2D *buffer;
    ID2D1RenderTarget *target;
    ID2D1SolidColorBrush *brush;
    int w,h;
} Canvas;
#define FREE_UI(x) do { if(x) { IUnknown_Release((IUnknown*)(x)); (x)=NULL; } } while(0)
