#pragma once
typedef struct { Vec3 point,color; unsigned screen; } LineVertex;
typedef struct {
    Arena storage;
    LineVertex *vertices;
    unsigned count,capacity;
    ID3D11Buffer *buffer;
    ID3D11ShaderResourceView *srv;
    ID3D11VertexShader *vs;
    ID3D11PixelShader *ps;
} Lines;
void lines_destroy(Lines *);
void lines_draw(Renderer *);
