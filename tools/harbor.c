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
    harbor_destroy(&h);
    jobs_stop(jobs);
    renderer_destroy(gpu);
    arena_free(&a);
    return arena_check()?0:1;
}
