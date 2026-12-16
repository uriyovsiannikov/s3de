#pragma once

typedef struct {
    unsigned width,height;
    DXGI_FORMAT format;
    ID3D11RenderTargetView *rt;
    ID3D11ShaderResourceView *srv;
} Image;

typedef struct {
    Image mist,sky,scene,history[2],meter[2];
    ID3D11PixelShader *resolve,*expose;
    Mat4 previous;
    unsigned sequence;
    float shift[2];
    ID3D11PixelShader *atmosphere,*outdoor,*volume;
    ID3D11PixelShader *diffuse;
    Image skin;
    Image hdr,glow,scratch,ao;
    ID3D11PixelShader *occlusion;
    ID3D11PixelShader *bright,*blur_x,*blur_y;
    ID3D11SamplerState *clamp;
    ID3D11VertexShader *fullscreen;
    ID3D11PixelShader *tone;
} Post;

bool post_init(Renderer *);
bool post_resize(Renderer *,unsigned width,unsigned height);
void post_release_views(Post *);
void post_destroy(Post *);
void post_finish(Renderer *);
void post_occlusion(Renderer *);
void sky_draw(Renderer *);
bool diffusion_prepare(Renderer *);
