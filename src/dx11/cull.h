#pragma once
typedef struct {
    ID3D11Buffer *args,*indices;
    ID3D11UnorderedAccessView *counts,*output;
    ID3D11ShaderResourceView *visible;
    ID3D11ComputeShader *filter;
    bool enabled,occlusion;
} Culling;

bool cull_create(Renderer *);
void cull_destroy(Culling *);
