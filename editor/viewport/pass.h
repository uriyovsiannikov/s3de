#pragma once
#include "../../src/dx11/internal.h"
#include "view.h"

typedef struct {
    Mat4 view;
    Vec3 eye;
    float ortho,width,height,grid,dpi;
} ProjectionData;
typedef struct {
    Vec3 x; unsigned code;
    Vec3 y; float emission;
    Vec3 z; float padding;
    Vec3 origin; float reserved;
    Vec3 tint; float pad;
} ShapeData;
typedef struct SelectionPass {
    ID3D11VertexShader *shape,*screen;
    ID3D11PixelShader *identify,*overlay;
    ID3D11Buffer *scene,*object;
    ID3D11Texture2D *image,*read;
    ID3D11RenderTargetView *target;
    ID3D11DepthStencilView *depth;
    ID3D11ShaderResourceView *ids;
    ID3D11BlendState *blend;
    unsigned w,h;
} SelectionPass;
bool pass_resize(Renderer *,SelectionPass *);
bool pass_draw(Renderer *,void *);
