#include "../src/dx11/internal.h"
#include "../demo/harbor/harbor.h"
#include "../tests/frame.h"
#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
static int compare(const void *x,const void *y) {
    double a=*(const double*)x,b=*(const double*)y;
    return (a>b)-(a<b);
}
static void travel(Harbor *h,GlobalPoint p) {
    h->camera.position=regions_local(h->land,p);
    for(unsigned i=0;i<120;i++) {
        assert(harbor_frame(h,1.f/60));
        if(!regions_busy(h->land)) {
            GlobalPoint base=regions_origin(h->land);
            assert(base.x==floor(p.x/128)*128 && base.z==floor(p.z/128)*128);
            return;
        }
        Sleep(1);
    }
    assert(false);
}
static void verify_stream(Harbor *h) {
    Placement tree=h->trees[2*113];
    size_t mark=h->streams.used;
    ID3D11ShaderResourceView *resident=h->gpu->populations.slots[0].vertices;
    ID3D11ShaderResourceView_AddRef(resident);
    travel(h,(GlobalPoint){131,20,23});
    assert(fabsf(h->trees[0].position.x+128-tree.position.x)<.001f);
    assert(h->trees[0].position.z==tree.position.z);
    travel(h,(GlobalPoint){-8191,22,4099});
    travel(h,(GlobalPoint){29.7,4.2,23});
    assert(h->streams.used==mark && h->gpu->populations.slots[0].vertices==resident);
    assert(!memcmp(&tree,h->trees+2*113,sizeof(tree)));
    assert(h->world->local[h->beacon].position.x==34 && h->world->local[h->beacon].position.z==47);
    DROP(resident);
    puts("Harbor round trip, shared forest tiles and resident vertex storage OK");
}
int main(void) {
    Arena a;
    assert(arena_init(&a,9*1024*1024));
    World *w=world_create(&a);
    Jobs *jobs=jobs_create(&a,4);
    Renderer *gpu=renderer_offscreen(&a,1920,1080,true);
    assert(w && jobs && gpu);
    renderer_gpu_culling(gpu,true);
    Harbor h;
    assert(harbor_create(&h,&a,gpu,w,jobs));
    double times[120],passes[PASS_COUNT]={0},mean=0;
    for(unsigned i=0;i<144;i++) {
        h.camera.yaw=harbor_view().yaw+.11f*sinf(.042f*i);
        double start=cpu_ms();
        unsigned pixel;
        assert(harbor_frame(&h,1.f/60) && renderer_probe(gpu,&pixel));
        if(i<24) continue;
        times[i-24]=cpu_ms()-start;
        mean+=times[i-24]/120;
        Timeline t=renderer_timeline(gpu);
        for(unsigned j=0;j<PASS_COUNT;j++) passes[j]+=t.gpu[j]/120;
    }
    qsort(times,120,sizeof(double),compare);
    printf("Harbor 1080p native %u LODs, %u instances, mean %.3f median %.3f p95 %.3f ms\n",
           h.levels,renderer_stats(gpu).submitted,mean,times[59],times[113]);
    printf("GPU shadow/depth/lights/shading/post");
    for(unsigned i=0;i<PASS_COUNT;i++) printf(" %.3f",passes[i]);
    puts(" ms");
    assert(h.levels>=2 && !regions_busy(h.land) && renderer_stats(gpu).submitted>2000);
    assert(write_frame(gpu,"out/harbor.bmp"));
    h.night=true;
    for(int i=0;i<30;i++) assert(harbor_frame(&h,1.f/60));
    assert(write_frame(gpu,"out/night.bmp"));
    verify_stream(&h);
    harbor_destroy(&h);
    jobs_stop(jobs);
    renderer_destroy(gpu);
    arena_free(&a);
    return arena_check()?0:1;
}
