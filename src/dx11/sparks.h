#pragma once
typedef struct {
    ID3D11VertexShader *vs;
    ID3D11PixelShader *ps;
    ID3D11BlendState *blend;
    ID3D11DepthStencilState *depth;
    ID3D11Buffer *buffer;
    ID3D11ShaderResourceView *srv;
    unsigned capacity,count;
} Sparks;
void sparks_destroy(Sparks *);
void sparks_draw(Renderer *);
