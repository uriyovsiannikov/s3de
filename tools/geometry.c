#include "../src/dx11/internal.h"
#undef NDEBUG
#include <assert.h>

static int load_level(GeometryStream *s,Renderer *r,unsigned target) {
    for(unsigned i=0;i<2000;i++) {
        int n=geometry_pump(s,r,0,target);
        if(n<0 || (unsigned)n>=target) return n;
        Sleep(1);
    }
    return -2;
}
static unsigned count_visible(Renderer *r,World *w,float distance) {
    Camera camera={{0,0,-distance},0,0};
    unsigned pixel;
    assert(render_camera(r,w,NULL,camera) && renderer_probe(r,&pixel));
    ID3D11Buffer *read=NULL;
    D3D11_BUFFER_DESC b={.ByteWidth=16,.Usage=D3D11_USAGE_STAGING,.CPUAccessFlags=D3D11_CPU_ACCESS_READ};
    assert(SUCCEEDED(DEV(CreateBuffer,&b,NULL,&read)));
    CTX(CopyResource,(ID3D11Resource*)read,(ID3D11Resource*)r->populations.slots[0].args);
    D3D11_MAPPED_SUBRESOURCE map;
    assert(SUCCEEDED(CTX(Map,(ID3D11Resource*)read,0,D3D11_MAP_READ,0,&map)));
    unsigned visible=((unsigned*)map.pData)[1];
    CTX(Unmap,(ID3D11Resource*)read,0);
    DROP(read);
    return visible;
}
void measure_geometry(Arena *a,Renderer *r,World *w,Placement *items) {
    MeshVertex v[289];
    unsigned idx[1536],n=0;
    for(unsigned i=0;i<289;i++) {
        v[i]=(MeshVertex){{(int)(i%17)-8,(int)(i/17)-8,0},{0,0,-1},0,0};
        if(i%17 && i>=17) {
            unsigned tri[]={i-18,i-1,i,i-18,i,i-17};
            memcpy(idx+n,tri,sizeof(tri));
            n+=6;
        }
    }
    const wchar_t *path=L"out/grid.s3geo";
    assert(geometry_cook(path,v,289,idx,n));
    items[0]=(Placement){{0},1,{1,1,1},0};
    GeometryStream *s=geometry_open(a,path,items,1,8);
    assert(load_level(s,r,1)==1 && count_visible(r,w,16)==1);
    assert(load_level(s,r,4)==4);
    unsigned near_count=count_visible(r,w,16),far_count=count_visible(r,w,500);
    printf("4 LODs, near %u, far %u meshlets\n",near_count,far_count);
    assert(near_count==16 && far_count==1);
    ID3D11ShaderResourceView *resident=r->populations.slots[0].vertices;
    Placement moved=items[0];
    moved.position.x=1000;
    assert(!population_place(r,0,&moved,2) && population_place(r,0,&moved,1));
    assert(count_visible(r,w,16)==0 && r->populations.slots[0].vertices==resident);
    assert(population_place(r,0,items,1) && count_visible(r,w,16)==near_count);
    geometry_close(s);
    for(unsigned i=0;i<50000;i++) {
        items[i]=items[0];
        items[i].position=(Vec3){((int)(i%250)-125)*18.f,0,(i/250)*18.f};
    }
    s=geometry_open(a,path,items,50000,8);
    assert(load_level(s,r,4)==4);
    unsigned count=count_visible(r,w,16);
    printf("25.6M source triangles, %u meshlets after GPU selection\n",count);
    assert(count && count<50000*16);
    geometry_close(s);
    items[0].position=(Vec3){0};
    s=geometry_open(a,path,items,1,8);
    assert(load_level(s,r,3)==3);
    FILE *f=_wfopen(path,L"r+b");
    assert(f && !fseek(f,-1,SEEK_END) && fputc(1,f)==1 && !fclose(f));
    int result=load_level(s,r,4);
    unsigned fallback=count_visible(r,w,16);
    fprintf(stderr,"damaged page result %d, fallback %u\n",result,fallback);
    assert(result==-1 && fallback==4);
    geometry_close(s);
}
