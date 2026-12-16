#include "../src/dx11/internal.h"
#include "effects.h"

static unsigned read_count(Renderer *r,ID3D11Buffer *args,unsigned bytes) {
    ID3D11Buffer *read=NULL;
    D3D11_BUFFER_DESC b={.ByteWidth=bytes,.Usage=D3D11_USAGE_STAGING,.CPUAccessFlags=D3D11_CPU_ACCESS_READ};
    assert(SUCCEEDED(DEV(CreateBuffer,&b,NULL,&read)));
    CTX(CopyResource,(ID3D11Resource*)read,(ID3D11Resource*)args);
    D3D11_MAPPED_SUBRESOURCE map;
    assert(SUCCEEDED(CTX(Map,(ID3D11Resource*)read,0,D3D11_MAP_READ,0,&map)));
    unsigned n=((unsigned*)map.pData)[1];
    CTX(Unmap,(ID3D11Resource*)read,0);
    DROP(read);
    return n;
}
static unsigned survivors(Renderer *r) { return read_count(r,r->cull.args,20); }
static void clusters(Renderer *r,World *w) {
    world_reset(w);
    MeshVertex v[]={{{-1,-1,0},{0,0,-1},0,0},{{0,1,0},{0,0,-1},0,0},
                    {{1,-1,0},{0,0,-1},0,0},{{100,-1,0},{0,0,-1},0,0},
                    {{101,1,0},{0,0,-1},0,0},{{102,-1,0},{0,0,-1},0,0}};
    unsigned indices[192];
    for(unsigned i=0;i<192;i++) indices[i]=i%3+(i>=96?3:0);
    Placement item={{0,0,4},1,{1,0,0},0};
    assert(population_set(r,0,v,6,indices,192,&item,1));
    Population *p=r->populations.slots;
    assert(p->clusters==2 && render(r,w,NULL,(Vec3){0}));
    assert(read_count(r,p->args,16)==1);
    assert(render(r,w,NULL,(Vec3){0,0,-120}) && read_count(r,p->args,16)==2);
    assert(render(r,w,NULL,(Vec3){0,0,10}) && !read_count(r,p->args,16));
    population_clear(r,0);
    puts("Single instance meshlet visibility 1, 2, 0 OK");
}
void test_culling(Renderer *r,World *w) {
    world_reset(w);
    unsigned front=block(w,(Vec3){0,0,3},(Vec3){2,2,.1f});
    unsigned back=block(w,(Vec3){0,0,8},(Vec3){.2f,.2f,.2f});
    block(w,(Vec3){30,0,2},(Vec3){1,1,1});
    w->box[front].color=(Vec3){1,0,0};
    Camera cam={0};
    unsigned cpu=red_pixel(r,w,cam,render_defaults());
    renderer_gpu_culling(r,true);
    unsigned gpu=red_pixel(r,w,cam,render_defaults());
    unsigned n=survivors(r);
    printf("GPU cull: %u survivors, red %u/%u\n",n,cpu,gpu);
    fflush(stdout);
    assert(n==1 && cpu==gpu && renderer_stats(r).indirect==2);
    w->local[front].position.x=5;
    assert(render_camera(r,w,NULL,cam) && survivors(r)==2);
    w->local[front].position.x=50;
    assert(render_camera(r,w,NULL,cam) && survivors(r)==1);
    w->local[back].position.z=-1;
    assert(render_camera(r,w,NULL,cam) && survivors(r)==0);
    unsigned id=mesh_load_binary(r,L"out/triangle.s3mesh");
    assert(id<MAX_MESHES && mesh_lod(r,0,id,6));
    assert(!mesh_lod(r,id,0,2));
    w->local[back].position.z=8;
    assert(render_camera(r,w,NULL,cam) && r->end[id]-r->start[id]==1);
    assert(mesh_lod(r,0,0,0));
    renderer_gpu_culling(r,false);
    clusters(r,w);
}
