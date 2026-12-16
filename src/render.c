#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include "s3de.h"

typedef struct { Vec3 pos; float radius; Vec3 color; float pad; } Lamp;
typedef struct { float width,height,aspect; unsigned count; Lamp lights[MAX_LIGHTS]; } Frame;
typedef struct { Vec3 pos; float yaw; Vec3 extent; float pad; Vec3 color; float unused; } Instance;
_Static_assert(sizeof(Frame)==2064 && sizeof(Instance)==48,"HLSL layout");

struct Renderer {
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
    Vec3 camera;
    Instance data[CAPACITY];
    unsigned counts[16];
};
#define DROP(x) do { if(x) { (x)->lpVtbl->Release(x); (x)=NULL; } } while(0)
#define CHECK(expr) do { HRESULT hr_=(expr); if(FAILED(hr_)) { \
    fprintf(stderr,"DX11 line %d: %08lx\n",__LINE__,(unsigned long)hr_); goto fail; } } while(0)
#define DEV(method,...) r->d->lpVtbl->method(r->d,__VA_ARGS__)
#define CTX(method,...) r->c->lpVtbl->method(r->c,__VA_ARGS__)

static void release_views(Renderer *r) {
    if(r->c) ID3D11DeviceContext_ClearState(r->c);
    DROP(r->target); DROP(r->color); DROP(r->z); DROP(r->depth);
    DROP(r->mask); DROP(r->tiles);
}
void renderer_destroy(Renderer *r) {
    if(!r) return;
    release_views(r);
    DROP(r->objects); DROP(r->instances); DROP(r->frame);
    DROP(r->vs); DROP(r->cs); DROP(r->ps); DROP(r->equal);
    DROP(r->swap); DROP(r->c); DROP(r->d);
}
bool renderer_resize(Renderer *r,unsigned w,unsigned h) {
    if(!w || !h) return false;
    release_views(r);
    ID3D11Texture2D *tex=NULL;
    D3D11_TEXTURE2D_DESC t={.Width=w,.Height=h,.MipLevels=1,.ArraySize=1,
        .Format=DXGI_FORMAT_R8G8B8A8_UNORM,.SampleDesc.Count=1,.BindFlags=D3D11_BIND_RENDER_TARGET};
    if(r->swap) {
        CHECK(IDXGISwapChain_ResizeBuffers(r->swap,0,w,h,DXGI_FORMAT_UNKNOWN,0));
        CHECK(IDXGISwapChain_GetBuffer(r->swap,0,&IID_ID3D11Texture2D,(void**)&r->color));
    } else CHECK(DEV(CreateTexture2D,&t,NULL,&r->color));
    CHECK(DEV(CreateRenderTargetView,(ID3D11Resource*)r->color,NULL,&r->target));
    t.Format=DXGI_FORMAT_R32_TYPELESS;
    t.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
    CHECK(DEV(CreateTexture2D,&t,NULL,&tex));
    D3D11_DEPTH_STENCIL_VIEW_DESC ds={.Format=DXGI_FORMAT_D32_FLOAT,.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D};
    CHECK(DEV(CreateDepthStencilView,(ID3D11Resource*)tex,&ds,&r->z));
    D3D11_SHADER_RESOURCE_VIEW_DESC sv={.Format=DXGI_FORMAT_R32_FLOAT,
        .ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D,.Texture2D.MipLevels=1};
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)tex,&sv,&r->depth));
    DROP(tex);
    t.Width=(w+15)/16; t.Height=(h+15)/16;
    t.Format=DXGI_FORMAT_R32G32_UINT;
    t.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_UNORDERED_ACCESS;
    CHECK(DEV(CreateTexture2D,&t,NULL,&tex));
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)tex,NULL,&r->mask));
    CHECK(DEV(CreateUnorderedAccessView,(ID3D11Resource*)tex,NULL,&r->tiles));
    DROP(tex);
    r->width=w; r->height=h;
    return true;
fail:
    DROP(tex);
    release_views(r);
    return false;
}

static bool shaders(Renderer *r) {
    WCHAR path[MAX_PATH];
    DWORD len=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!len || len>=MAX_PATH) return false;
    WCHAR *name=wcsrchr(path,L'\\');
    if(!name || name-path+15>=MAX_PATH) return false;
    wcscpy(name+1,L"forward.hlsl");
    const char *entry[]={"vsMain","csMain","psMain"};
    const char *profile[]={"vs_5_0","cs_5_0","ps_5_0"};
    ID3DBlob *code=NULL,*errors=NULL;
    for(int i=0;i<3;i++) {
        const D3D_SHADER_MACRO macros[]={{"COMPUTE",i==1?"1":"0"},{NULL,NULL}};
        HRESULT hr=D3DCompileFromFile(path,macros,NULL,entry[i],profile[i],
            D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors);
        if(errors) fprintf(stderr,"%s\n",(char*)ID3D10Blob_GetBufferPointer(errors));
        DROP(errors);
        CHECK(hr);
        void *bytes=ID3D10Blob_GetBufferPointer(code);
        SIZE_T size=ID3D10Blob_GetBufferSize(code);
        if(i==0) CHECK(DEV(CreateVertexShader,bytes,size,NULL,&r->vs));
        if(i==1) CHECK(DEV(CreateComputeShader,bytes,size,NULL,&r->cs));
        if(i==2) CHECK(DEV(CreatePixelShader,bytes,size,NULL,&r->ps));
        DROP(code);
    }
    return true;
fail:
    DROP(code);
    return false;
}
Renderer *renderer_create(Arena *a,void *hwnd,unsigned w,unsigned h) {
    Renderer *r=TAKE(a,Renderer,1);
    if(!r) return NULL;
    memset(r,0,sizeof(*r));
    D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
    DXGI_SWAP_CHAIN_DESC sc={.BufferDesc={.Width=w,.Height=h,.Format=DXGI_FORMAT_R8G8B8A8_UNORM},
        .SampleDesc.Count=1,.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT,
        .BufferCount=2,.OutputWindow=hwnd,.Windowed=TRUE,.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD};
    CHECK(D3D11CreateDeviceAndSwapChain(NULL,hwnd?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP,
        NULL,0,&level,1,D3D11_SDK_VERSION,hwnd?&sc:NULL,hwnd?&r->swap:NULL,&r->d,NULL,&r->c));
    if(!shaders(r)) goto fail;
    D3D11_DEPTH_STENCIL_DESC state={.DepthEnable=TRUE,.DepthFunc=D3D11_COMPARISON_EQUAL,
        .DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO};
    CHECK(DEV(CreateDepthStencilState,&state,&r->equal));
    D3D11_BUFFER_DESC b={.ByteWidth=sizeof(Frame),.BindFlags=D3D11_BIND_CONSTANT_BUFFER};
    CHECK(DEV(CreateBuffer,&b,NULL,&r->frame));
    b.ByteWidth=sizeof(r->data);
    b.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    b.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
    b.StructureByteStride=sizeof(Instance);
    CHECK(DEV(CreateBuffer,&b,NULL,&r->instances));
    D3D11_SHADER_RESOURCE_VIEW_DESC sv={.ViewDimension=D3D11_SRV_DIMENSION_BUFFER,.Buffer.NumElements=CAPACITY};
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)r->instances,&sv,&r->objects));
    if(!renderer_resize(r,w,h)) goto fail;
    return r;
fail:
    renderer_destroy(r);
    return NULL;
}
static Vec3 relative(Vec3 p,Vec3 c) {
    return (Vec3){p.x-c.x,p.y-c.y,p.z-c.z};
}
enum { CHUNK=CAPACITY/16 };
static void gather(void *ctx,unsigned group) {
    Renderer *r=ctx;
    World *w=r->world;
    unsigned first=group*CHUNK,n=0;
    for(unsigned i=first;i<first+CHUNK;i++) {
        if(!(w->mask[i]&BOX)) continue;
        Box b=w->box[i];
        r->data[first+n++]=(Instance){relative(w->position[i],r->camera),b.yaw,b.size,0,b.color,0};
    }
    r->counts[group]=n;
}
bool render(Renderer *r,World *w,Jobs *jobs,Vec3 camera) {
    r->world=w;
    r->camera=camera;
    jobs_run(jobs,gather,r,16);
    unsigned n=0;
    for(unsigned g=0;g<16;g++) {
        memmove(r->data+n,r->data+g*CHUNK,r->counts[g]*sizeof(Instance));
        n+=r->counts[g];
    }
    Frame f={.width=r->width,.height=r->height,.aspect=(float)r->width/r->height};
    for(unsigned i=0;i<CAPACITY && f.count<MAX_LIGHTS;i++) {
        if(!(w->mask[i]&LIGHT)) continue;
        Light l=w->light[i];
        if(l.radius>0) f.lights[f.count++]=(Lamp){relative(w->position[i],camera),l.radius,l.color,0};
    }
    CTX(UpdateSubresource,(ID3D11Resource*)r->frame,0,NULL,&f,0,0);
    D3D11_BOX range={0,0,0,n*sizeof(Instance),1,1};
    if(n) CTX(UpdateSubresource,(ID3D11Resource*)r->instances,0,&range,r->data,0,0);
    D3D11_VIEWPORT vp={0,0,f.width,f.height,0,1};
    CTX(RSSetViewports,1,&vp);
    CTX(IASetPrimitiveTopology,D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    CTX(VSSetConstantBuffers,0,1,&r->frame);
    CTX(VSSetShaderResources,0,1,&r->objects);
    CTX(VSSetShader,r->vs,NULL,0);
    CTX(PSSetShader,NULL,NULL,0);
    CTX(OMSetDepthStencilState,NULL,0);
    CTX(OMSetRenderTargets,0,NULL,r->z);
    CTX(ClearDepthStencilView,r->z,D3D11_CLEAR_DEPTH,1,0);
    CTX(DrawInstanced,36,n,0,0);
    CTX(OMSetRenderTargets,0,NULL,NULL);

    ID3D11ShaderResourceView *none=NULL;
    ID3D11UnorderedAccessView *off=NULL;
    CTX(PSSetShaderResources,2,1,&none);
    CTX(CSSetShader,r->cs,NULL,0);
    CTX(CSSetConstantBuffers,0,1,&r->frame);
    CTX(CSSetShaderResources,1,1,&r->depth);
    CTX(CSSetUnorderedAccessViews,0,1,&r->tiles,NULL);
    CTX(Dispatch,(r->width+15)/16,(r->height+15)/16,1);
    CTX(CSSetUnorderedAccessViews,0,1,&off,NULL);
    CTX(CSSetShaderResources,1,1,&none);

    const float sky[]={0.045f,0.065f,0.11f,1};
    CTX(ClearRenderTargetView,r->target,sky);
    CTX(OMSetRenderTargets,1,&r->target,r->z);
    CTX(OMSetDepthStencilState,r->equal,0);
    CTX(PSSetConstantBuffers,0,1,&r->frame);
    CTX(PSSetShaderResources,2,1,&r->mask);
    CTX(PSSetShader,r->ps,NULL,0);
    CTX(DrawInstanced,36,n,0,0);
    return !r->swap || SUCCEEDED(IDXGISwapChain_Present(r->swap,1,0));
}
bool renderer_probe(Renderer *r,unsigned *rgba) {
    ID3D11Texture2D *pixel=NULL;
    D3D11_TEXTURE2D_DESC t={.Width=1,.Height=1,.MipLevels=1,.ArraySize=1,
        .Format=DXGI_FORMAT_R8G8B8A8_UNORM,.SampleDesc.Count=1,.Usage=D3D11_USAGE_STAGING,
        .CPUAccessFlags=D3D11_CPU_ACCESS_READ};
    CHECK(DEV(CreateTexture2D,&t,NULL,&pixel));
    unsigned x=r->width/2,y=r->height/2;
    D3D11_BOX box={x,y,0,x+1,y+1,1};
    CTX(CopySubresourceRegion,(ID3D11Resource*)pixel,0,0,0,0,(ID3D11Resource*)r->color,0,&box);
    D3D11_MAPPED_SUBRESOURCE map;
    CHECK(CTX(Map,(ID3D11Resource*)pixel,0,D3D11_MAP_READ,0,&map));
    memcpy(rgba,map.pData,4);
    CTX(Unmap,(ID3D11Resource*)pixel,0);
    DROP(pixel);
    return true;
fail:
    DROP(pixel);
    return false;
}
