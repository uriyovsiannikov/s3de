#include "pass.h"

static void discard(SelectionPass *p) {
    DROP(p->ids); DROP(p->image); DROP(p->read); DROP(p->depth); DROP(p->target);
    p->w=p->h=0;
}
void pass_free(Editor *e) {
    SelectionPass *p=e->pass;
    if(!p) return;
    discard(p);
    DROP(p->scene); DROP(p->object); DROP(p->blend);
    DROP(p->shape); DROP(p->screen); DROP(p->identify); DROP(p->overlay);
    e->scene.gpu->before_ui=NULL;
    e->pass=NULL;
}
bool pass_resize(Renderer *r,SelectionPass *p) {
    if(p->w==r->output_w && p->h==r->output_h) return true;
    discard(p);
    ID3D11Texture2D *depth=NULL;
    D3D11_TEXTURE2D_DESC t={.Width=r->output_w,.Height=r->output_h,.MipLevels=1,.ArraySize=1,
        .Format=DXGI_FORMAT_R32G32_FLOAT,.SampleDesc.Count=1,
        .BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE};
    CHECK(DEV(CreateTexture2D,&t,NULL,&p->image));
    CHECK(DEV(CreateRenderTargetView,(ID3D11Resource*)p->image,NULL,&p->target));
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)p->image,NULL,&p->ids));
    t.BindFlags=D3D11_BIND_DEPTH_STENCIL;
    t.Format=DXGI_FORMAT_D32_FLOAT;
    CHECK(DEV(CreateTexture2D,&t,NULL,&depth));
    CHECK(DEV(CreateDepthStencilView,(ID3D11Resource*)depth,NULL,&p->depth));
    DROP(depth);
    t.Format=DXGI_FORMAT_R32G32_FLOAT;
    t.Usage=D3D11_USAGE_STAGING; t.BindFlags=0; t.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    CHECK(DEV(CreateTexture2D,&t,NULL,&p->read));
    p->w=t.Width; p->h=t.Height;
    return true;
fail:
    DROP(depth);
    discard(p);
    return false;
}
static bool shader(Editor *e,const wchar_t *file,const char *name,ID3D11VertexShader **vs,ID3D11PixelShader **ps) {
    wchar_t path[260];
    Renderer *r=e->scene.gpu;
    ID3DBlob *code=NULL,*errors=NULL;
    if(!file_join(path,e->exe,file)) return false;
    CHECK(D3DCompileFromFile(path,NULL,NULL,name,vs?"vs_5_0":"ps_5_0",0,0,&code,&errors));
    void *bytes=ID3D10Blob_GetBufferPointer(code);
    size_t size=ID3D10Blob_GetBufferSize(code);
    if(vs) CHECK(DEV(CreateVertexShader,bytes,size,NULL,vs));
    else CHECK(DEV(CreatePixelShader,bytes,size,NULL,ps));
    DROP(code); DROP(errors);
    return true;
fail:
    if(errors) {
        FILE *log=file_join(path,e->exe,L"editor-shader.log")?_wfopen(path,L"w"):NULL;
        if(log) { fprintf(log,"%s",(char*)ID3D10Blob_GetBufferPointer(errors)); fclose(log); }
    }
    DROP(code); DROP(errors);
    return false;
}
bool pass_init(Editor *e) {
    Renderer *r=e->scene.gpu;
    SelectionPass *p=e->pass=TAKE(&e->memory,SelectionPass,1);
    if(!p) return false;
    *p=(SelectionPass){0};
    if(!shader(e,L"geometry.fx","shapeVS",&p->shape,NULL) ||
       !shader(e,L"geometry.fx","shapePS",NULL,&p->identify) ||
       !shader(e,L"overlay.fx","screenVS",&p->screen,NULL) ||
       !shader(e,L"overlay.fx","screenPS",NULL,&p->overlay)) goto fail;
    D3D11_BUFFER_DESC b={.ByteWidth=sizeof(ProjectionData),.BindFlags=D3D11_BIND_CONSTANT_BUFFER};
    CHECK(DEV(CreateBuffer,&b,NULL,&p->scene));
    b.ByteWidth=sizeof(ShapeData);
    CHECK(DEV(CreateBuffer,&b,NULL,&p->object));
    D3D11_BLEND_DESC blend={.RenderTarget[0]={TRUE,D3D11_BLEND_SRC_ALPHA,D3D11_BLEND_INV_SRC_ALPHA,
        D3D11_BLEND_OP_ADD,D3D11_BLEND_ONE,D3D11_BLEND_ZERO,D3D11_BLEND_OP_ADD,15}};
    CHECK(DEV(CreateBlendState,&blend,&p->blend));
    r->before_ui=pass_draw;
    return true;
fail:
    pass_free(e);
    return false;
}
