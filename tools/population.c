#include "../src/dx11/internal.h"
#undef NDEBUG
#include <assert.h>

void measure_geometry(Arena *,Renderer *,World *,Placement *);
static void measure(Renderer *r,World *w,Placement *items,unsigned n) {
    MeshVertex v[]={{{-.35f,0,0},{0,0,-1},0,0},{{0,.8f,0},{0,0,-1},0,1},
                    {{.35f,0,0},{0,0,-1},1,0}};
    unsigned indices[]={0,1,2};
    for(unsigned i=0;i<n;i++) {
        Vec3 pos={(int)(i%1000)-500,0,(int)(i/1000)-32};
        items[i]=(Placement){pos,1,{.2f,.6f,.2f},0};
    }
    assert(population_set(r,0,v,3,indices,3,items,n));
    Camera c={{0,3,-4},0,-.12f};
    unsigned pixel;
    assert(render_camera(r,w,NULL,c) && renderer_probe(r,&pixel));
    double start=cpu_ms();
    for(unsigned i=0;i<5;i++) {
        c.yaw+=.02f;
        assert(render_camera(r,w,NULL,c) && renderer_probe(r,&pixel));
    }
    double ms=(cpu_ms()-start)/5;
    D3D11_BUFFER_DESC b={.ByteWidth=16,.Usage=D3D11_USAGE_STAGING,.CPUAccessFlags=D3D11_CPU_ACCESS_READ};
    ID3D11Buffer *read=NULL;
    assert(SUCCEEDED(DEV(CreateBuffer,&b,NULL,&read)));
    CTX(CopyResource,(ID3D11Resource*)read,(ID3D11Resource*)r->populations.slots[0].args);
    D3D11_MAPPED_SUBRESOURCE map;
    assert(SUCCEEDED(CTX(Map,(ID3D11Resource*)read,0,D3D11_MAP_READ,0,&map)));
    unsigned visible=((unsigned*)map.pData)[1];
    CTX(Unmap,(ID3D11Resource*)read,0);
    DROP(read);
    printf("%u GPU instances, %u surviving clusters, %.3f ms synchronized frame\n",n,visible,ms);
    assert(visible && visible<n && renderer_stats(r).submitted==n && renderer_stats(r).indirect==2);
}
int main(void) {
    Arena a;
    assert(arena_init(&a,40*1024*1024));
    World *w=world_create(&a);
    Renderer *r=renderer_offscreen(&a,640,360,true);
    Placement *items=TAKE(&a,Placement,1000000);
    assert(w && r && items);
    renderer_gpu_culling(r,true);
    measure(r,w,items,100000);
    measure(r,w,items,1000000);
    measure_geometry(&a,r,w,items);
    renderer_destroy(r);
    arena_free(&a);
    return arena_check()?0:1;
}
