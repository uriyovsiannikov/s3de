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
#include "sparks.h"
#include "population.h"

#include "layout.h"
enum { SHADOW_SIZE=1024 };
struct Renderer {
    bool (*before_ui)(Renderer *,void *);
    UI *ui;
    Overlay overlay;
    void *ui_context;
    unsigned dpi;
    unsigned shader_hash,mode;
    FrameStats stats;
    Lines lines;
    Sparks sparks;
    Populations populations;
    unsigned execution[PASS_COUNT];
    Timer timer;
    Post post;
    Culling cull;
    RenderSettings settings;
    Environment env;
    Projection projections[8];
    unsigned projection_count;
    bool outdoors;
    Jobs *jobs;
    bool shadow_valid;
    bool changed[16];
    ID3D11DepthStencilView *shadow_depth[3];
    ID3D11DeviceContext *deferred[3];
    ID3D11CommandList *commands[3];
    ID3D11ShaderResourceView *shadow_map;
    ID3D11SamplerState *compare;
    ID3D11VertexShader *shadow_vs;
    ID3D11Texture2D *atlas,*mip_source;
    ID3D11ShaderResourceView *mip_view;
    ID3D11ShaderResourceView *textures;
    ID3D11SamplerState *wrap;
    unsigned layers,allocated_layers;
    ID3D11ShaderResourceView *details,*hd_maps;
    ID3D11Buffer *detail_buffer;
    unsigned hd_layers,probe_capacity,scattering_layers;
    bool scatters[MAX_TEXTURES];
    ID3D11Buffer *probe_data;
    ID3D11ShaderResourceView *radiance;
    unsigned orm[MAX_TEXTURES];
    bool occupied[MAX_TEXTURES];
    struct { unsigned target; float below; } lod[MAX_MESHES];
    Mesh meshes[MAX_MESHES];
    unsigned mesh_count;
    ID3D11Device *d;
    ID3D11DeviceContext *c;
    IDXGISwapChain *swap;
    ID3D11VertexShader *vs;
    ID3D11ComputeShader *cs,*skin;
    ID3D11PixelShader *ps,*ps_detail,*decode_bc;
    ID3D11DepthStencilState *equal;
    ID3D11Buffer *frame,*instances;
    ID3D11ShaderResourceView *objects,*depth,*mask;
    ID3D11UnorderedAccessView *tiles;
    ID3D11RenderTargetView *target;
    ID3D11DepthStencilView *z,*read_z;
    ID3D11Texture2D *color,*probe;
    unsigned width,height,output_w,output_h;
    Lens lens;
    ResolutionPolicy resolution;
    float scale;
    uint64_t scale_frame;
    World *world;
    Mat4 view;
    Instance *data,*scratch;
    unsigned *keys,instance_capacity,start[MAX_MESHES],end[MAX_MESHES];
    ID3D11Buffer *batch;
    unsigned counts[16],visible_end[MAX_MESHES];
    bool *visible;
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
bool graph_compile(Renderer *);
Sample *graph_execute(Renderer *);
bool ui_draw(Renderer *);
void ui_release(Renderer *,bool shutdown);
unsigned stream_mesh(Renderer *,const MeshVertex *,unsigned,const unsigned *,unsigned);

enum { ATLAS_MIPS=7, LAYER_BYTES=(4*TEX_SIZE*TEX_SIZE-1)/3*4 };
bool texture_replace(Renderer *,unsigned,const uint32_t *);
unsigned texture_reserve(Renderer *);
bool generate_layer(Renderer *,unsigned);
void draw_cascades(Renderer *);
bool sky_prepare(Renderer *);

bool stream_update(Renderer *,unsigned,const MeshVertex *,unsigned,unsigned);
void skin_free(Mesh *);

bool scene_resize(Renderer *,unsigned,unsigned);
bool resolution_tick(Renderer *);
