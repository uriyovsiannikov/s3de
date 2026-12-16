#pragma once
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include "s3de.h"
#include "post.h"
#include "cull.h"
#include "timing.h"
#include "lines.h"

typedef struct { Vec3 pos; float radius; Vec3 color; float pad; } Lamp;
typedef struct { float width,height,aspect; unsigned count; Lamp lights[MAX_LIGHTS]; Mat4 view; RenderSettings settings; unsigned mode[4]; } Frame;
typedef struct { Affine model; Vec3 color; float unused; Material material; float reserved; Surface surface; } Instance;
_Static_assert(sizeof(Frame)==2160 && sizeof(Instance)==96,"HLSL layout");

typedef struct {
    ID3D11ShaderResourceView *vertices;
    ID3D11Buffer *indices;
    unsigned count;
    float radius;
    size_t bytes;
} Mesh;

enum { SHADOW_SIZE=1024 };
struct Renderer {
    unsigned shader_hash,mode;
    FrameStats stats;
    Lines lines;
    Timer timer;
    Post post;
    Culling cull;
    RenderSettings settings;
    ID3D11DepthStencilView *shadow_depth;
    ID3D11ShaderResourceView *shadow_map;
    ID3D11SamplerState *compare;
    ID3D11VertexShader *shadow_vs;
    ID3D11Texture2D *atlas;
    ID3D11ShaderResourceView *textures;
    ID3D11SamplerState *wrap;
    unsigned layers,allocated_layers;
    bool occupied[MAX_TEXTURES];
    struct { unsigned target; float below; } lod[MAX_MESHES];
    Mesh meshes[MAX_MESHES];
    unsigned mesh_count;
    ID3D11Device *d;
    ID3D11DeviceContext *c;
    IDXGISwapChain *swap;
    ID3D11VertexShader *vs;
    ID3D11ComputeShader *cs;
    ID3D11PixelShader *ps;
    ID3D11DepthStencilState *equal;
    ID3D11Buffer *frame,*instances;
    ID3D11ShaderResourceView *objects,*depth,*mask;
    ID3D11UnorderedAccessView *tiles;
    ID3D11RenderTargetView *target;
    ID3D11DepthStencilView *z;
    ID3D11Texture2D *color;
    unsigned width,height;
    World *world;
    Mat4 view;
    Instance data[CAPACITY],scratch[CAPACITY];
    unsigned keys[CAPACITY],start[MAX_MESHES],end[MAX_MESHES];
    ID3D11Buffer *batch;
    unsigned counts[16],visible_end[MAX_MESHES];
    bool visible[CAPACITY];
};
#define DROP(x) do { if(x) { (x)->lpVtbl->Release(x); (x)=NULL; } } while(0)
#define CHECK(expr) do { HRESULT hr_=(expr); if(FAILED(hr_)) { \
    fprintf(stderr,"DX11 line %d: %08lx\n",__LINE__,(unsigned long)hr_); goto fail; } } while(0)
#define DEV(method,...) r->d->lpVtbl->method(r->d,__VA_ARGS__)
#define CTX(method,...) r->c->lpVtbl->method(r->c,__VA_ARGS__)


void compute_lighting(Renderer *);
bool shaders(Renderer *r);
bool create_box(Renderer *r);
unsigned collect(Renderer *,Jobs *);
void draw_batches(Renderer *,bool shadows);
void trim_textures(Renderer *);
bool create_textures(Renderer *);
bool create_shadow(Renderer *);
void shadow_pass(Renderer *);

double cpu_ms(void);
void release_slot(Renderer *,bool mesh,unsigned slot);
