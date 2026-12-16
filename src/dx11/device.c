#include "internal.h"

static Renderer *create(Arena *a,void *hwnd,unsigned w,unsigned h,D3D_DRIVER_TYPE driver) {
    Renderer *r=TAKE(a,Renderer,1);
    if(!r) return NULL;
    memset(r,0,sizeof(*r));
    if(!graph_compile(r)) return NULL;
    r->settings=render_defaults();
    D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
    DXGI_SWAP_CHAIN_DESC sc={.BufferDesc={.Width=w,.Height=h,.Format=DXGI_FORMAT_B8G8R8A8_UNORM},
        .SampleDesc.Count=1,.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT,
        .BufferCount=2,.OutputWindow=hwnd,.Windowed=TRUE,.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD};
    CHECK(D3D11CreateDeviceAndSwapChain(NULL,driver,
        NULL,D3D11_CREATE_DEVICE_BGRA_SUPPORT,&level,1,D3D11_SDK_VERSION,hwnd?&sc:NULL,hwnd?&r->swap:NULL,&r->d,NULL,&r->c));
    if(!cull_create(r) || !post_init(r) || !create_shadow(r) || !create_textures(r) || !create_box(r) || !shaders(r)) goto fail;
    D3D11_DEPTH_STENCIL_DESC state={.DepthEnable=TRUE,.DepthFunc=D3D11_COMPARISON_EQUAL,
        .DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO};
    CHECK(DEV(CreateDepthStencilState,&state,&r->equal));
    D3D11_BUFFER_DESC b={.ByteWidth=sizeof(Frame),.BindFlags=D3D11_BIND_CONSTANT_BUFFER};
    CHECK(DEV(CreateBuffer,&b,NULL,&r->frame));
    b.ByteWidth=16;
    CHECK(DEV(CreateBuffer,&b,NULL,&r->batch));
    b.ByteWidth=sizeof(r->data);
    b.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    b.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
    b.StructureByteStride=sizeof(Instance);
    CHECK(DEV(CreateBuffer,&b,NULL,&r->instances));
    D3D11_SHADER_RESOURCE_VIEW_DESC sv={.ViewDimension=D3D11_SRV_DIMENSION_BUFFER,.Buffer.NumElements=CAPACITY};
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)r->instances,&sv,&r->objects));
    if(!renderer_resize(r,w,h)) goto fail;
    timer_init(r);
    return r;
fail:
    renderer_destroy(r);
    return NULL;
}

RenderSettings render_defaults(void) {
    return (RenderSettings){1,.18f,.85f,1};
}
bool renderer_settings(Renderer *r,RenderSettings s) {
    if(!r || !(s.exposure>0 && s.exposure<=64) || !(s.bloom>=0 && s.bloom<=4) ||
       !(s.occlusion>=0 && s.occlusion<=1) || !(s.shadow_softness>=0 && s.shadow_softness<=4))
        return false;
    r->settings=s;
    return true;
}

Renderer *renderer_create(Arena *a,void *hwnd,unsigned w,unsigned h) {
    return create(a,hwnd,w,h,hwnd?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP);
}
Renderer *renderer_offscreen(Arena *a,unsigned w,unsigned h,bool hardware) {
    return create(a,NULL,w,h,hardware?D3D_DRIVER_TYPE_HARDWARE:D3D_DRIVER_TYPE_WARP);
}
