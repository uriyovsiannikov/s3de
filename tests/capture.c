#include "../src/dx11/internal.h"
#include "../demo/scene.h"
#include "../demo/hud.h"
#include "../demo/flight.h"
#include "../demo/alpine/life.h"
#include <stdlib.h>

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

int main(int argc,char **argv) {
    Arena a;
    if(!arena_init(&a,9*1024*1024)) return 1;
    World *w=world_create(&a);
    Renderer *r=renderer_create(&a,NULL,960,540);
    if(r) renderer_gpu_culling(r,true);
    if(argc>1) {
        Valley v={0};
        Camera c=viewpoint();
        Jobs *jobs=jobs_create(&a,4);
        bool success=r && w && jobs && valley_create(&v,&a,r,w);
        bool living=!strcmp(argv[1],"living");
        bool shore=!strcmp(argv[1],"shore"),aerial=!strcmp(argv[1],"aerial");
        if(shore) c=(Camera){{2,1.9f,-21},.49f,-.21f};
        if(aerial) c=(Camera){{-12,44,-30},.47f,-.67f};
        Life life={.valley=&v};
        if(living && success) {
            success=figure_build(w,&life.player,false) && herd_create(&life,&a,w) && props_create(&life,&a,w);
            player_reset(&life,&c);
            float start_y=life.feet.y,crate_y=life.bodies[3].shape.center.y;
            for(unsigned frame=0;frame<90 && success;frame++) {
                float dt=1.f/60;
                player_step(&life,w,&c,(Vec3){0,0,frame<30?4:0},frame==2,dt);
                success=props_step(&life,w,jobs,dt);
                herd_step(&life,w,dt);
                life.time+=dt;
                if(frame==15 && life.feet.y<=start_y+.35f) success=false;
            }
            printf("Living Valley simulation ok=%d grounded=%d feet=%.3f %.3f %.3f crate=%.3f deer=%.3f\n",
                success,life.grounded,life.feet.x,life.feet.y,life.feet.z,life.bodies[3].shape.center.y,
                life.agents[0].position.z);
            if(!life.grounded || life.feet.z< -43.1f || life.bodies[3].shape.center.y>crate_y-1 ||
               !finite3(life.agents[0].position)) success=false;
        }
        v.time=living?life.time:(float)atof(argv[1]);
        if(argc>2) v.weather=(float)atof(argv[2]);
        for(unsigned i=0;i<3 && success;i++)
            success=valley_frame(&v,r,w,jobs,c,0) && render_camera(r,w,jobs,c);
        const char *path=shore?"out/shore.bmp":aerial?"out/aerial.bmp":living?"out/living.bmp":"out/valley.bmp";
        if(success) success=write_frame(r,path);
        background_join(&v.foliage);
        if(v.terrain) terrain_clear(v.terrain,r,w);
        jobs_stop(jobs);
        renderer_destroy(r);
        arena_free(&a);
        return success?0:1;
    }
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
