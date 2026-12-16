#include "../src/dx11/internal.h"
#include "../demo/scene.h"
#include "../demo/hud.h"
#include "../demo/flight.h"

static bool write_frame(Renderer *r,const char *path) {
    ID3D11Texture2D *staging=NULL;
    D3D11_TEXTURE2D_DESC t;
    ID3D11Texture2D_GetDesc(r->color,&t);
    t.Usage=D3D11_USAGE_STAGING;
    t.BindFlags=0;
    t.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    CHECK(DEV(CreateTexture2D,&t,NULL,&staging));
    CTX(CopyResource,(ID3D11Resource*)staging,(ID3D11Resource*)r->color);
    D3D11_MAPPED_SUBRESOURCE m;
    CHECK(CTX(Map,(ID3D11Resource*)staging,0,D3D11_MAP_READ,0,&m));
    FILE *f=fopen(path,"wb");
    unsigned bytes=t.Width*t.Height*4;
    BITMAPFILEHEADER header={0x4d42,54+bytes,0,0,54};
    BITMAPINFOHEADER info={.biSize=40,.biWidth=t.Width,.biHeight=-(LONG)t.Height,
        .biPlanes=1,.biBitCount=32,.biSizeImage=bytes};
    bool ok=f && fwrite(&header,sizeof(header),1,f) && fwrite(&info,sizeof(info),1,f);
    for(unsigned y=0;y<t.Height && ok;y++) {
        const unsigned char *src=(const unsigned char*)m.pData+y*m.RowPitch;
        for(unsigned x=0;x<t.Width;x++,src+=4) {
            unsigned char pixel[]={src[0],src[1],src[2],255};
            if(!fwrite(pixel,4,1,f)) { ok=false; break; }
        }
    }
    if(f && fclose(f)) ok=false;
    CTX(Unmap,(ID3D11Resource*)staging,0);
    DROP(staging);
    return ok;
fail:
    DROP(staging);
    return false;
}

int main(void) {
    Arena a;
    if(!arena_init(&a,3*1024*1024)) return 1;
    World *w=world_create(&a);
    Renderer *r=renderer_create(&a,NULL,960,540);
    if(r) renderer_gpu_culling(r,true);
    unsigned ids[LAMPS];
    bool ok=r && w && scene(r,w,ids);
    Physics *physics=ok?physics_create(&a,w):NULL;
    ok=physics!=NULL;
    if(ok) {
        for(int tick=0;tick<156;tick++) physics_step(physics,(Vec3){0,-12,0});
        animate(w,ids,156*PHYSICS_DT);
        Camera cam={{0,2.25f,-4},0,.11f};
        Hud hud={.renderer=r};
        ui_overlay(r,hud_draw,&hud,96);
        ok=flight_frame(r,w,156*PHYSICS_DT) && render_camera(r,w,NULL,cam) && write_frame(r,"out/frame.bmp");
    }
    demo_unload();
    renderer_destroy(r);
    arena_free(&a);
    return ok?0:1;
}
