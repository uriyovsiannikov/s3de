#include "../src/dx11/internal.h"
#include "../demo/alpine/life.h"
#include <psapi.h>
#include "timeline.h"
#include <stdlib.h>
#undef NDEBUG
#include <assert.h>

static void memory(const char *label) {
    PROCESS_MEMORY_COUNTERS_EX p={0};
    assert(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&p,sizeof(p)));
    printf("%s: arenas %.2f MiB, working set %.2f MiB, private %.2f MiB\n",label,
           arena_stats().bytes/1048576.,p.WorkingSetSize/1048576.,p.PrivateUsage/1048576.);
}
static int compare(const void *x,const void *y) {
    double a=*(const double*)x,b=*(const double*)y;
    return (a>b)-(a<b);
}
static void valley_bench(void) {
    double start=cpu_ms();
    Arena a;
    assert(arena_init(&a,9*1024*1024));
    World *w=world_create(&a);
    Jobs *jobs=jobs_create(&a,4);
    Renderer *r=renderer_offscreen(&a,1920,1080,true);
    assert(w && jobs && r);
    renderer_gpu_culling(r,true);
    printf("Renderer creation %.2f ms\n",cpu_ms()-start);
    memory("Empty DX11 scene");
    unsigned empty_pixel;
    assert(render(r,w,jobs,(Vec3){0}) && renderer_probe(r,&empty_pixel));
    memory("Empty frame synchronized");
    VideoMemory video;
    if(renderer_video_memory(r,&video))
        printf("DXGI local: %.2f of %.2f MiB\n",video.usage/1048576.,video.budget/1048576.);
    start=cpu_ms();
    Valley v;
    Life life={.valley=&v};
    Camera c;
    assert(valley_create(&v,&a,r,w) && figure_build(w,&life.player,false));
    assert(herd_create(&life,&a,w) && props_create(&life,&a,w));
    player_reset(&life,&c);
    double times[60],gpu[PASS_COUNT]={0},total=0;
    JobTrace trace;
    JobSpan *spans=TAKE(&a,JobSpan,4096);
    for(unsigned i=0;i<72;i++) {
        if(i==10) assert(jobs_trace(jobs,&trace,spans,4096));
        if(i==11) assert(jobs_trace(jobs,NULL,NULL,0));
        double begin=cpu_ms();
        float dt=1.f/60;
        c.yaw=.17f+.1f*sinf(i*.075f);
        player_step(&life,w,&c,(Vec3){0,0,1},false,dt);
        assert(props_step(&life,w,jobs,dt));
        herd_step(&life,w,dt);
        life.time+=dt;
        assert(valley_frame(&v,r,w,jobs,c,dt));
        unsigned pixel;
        assert(render_camera(r,w,jobs,c) && renderer_probe(r,&pixel));
        double end=cpu_ms();
        if(!i) printf("Scene setup through first synchronized valley frame %.2f ms\n",end-start);
        if(i<12) continue;
        times[i-12]=end-begin;
        total+=end-begin;
        Timeline t=renderer_timeline(r);
        for(unsigned j=0;j<PASS_COUNT;j++) gpu[j]+=t.gpu[j]/60;
    }
    assert(!trace.dropped && timeline_write("out/workers.html",&trace));
    qsort(times,60,sizeof(double),compare);
    printf("1080p valley: mean %.3f median %.3f p95 %.3f ms, GPU passes",total/60,times[29],times[56]);
    for(unsigned i=0;i<PASS_COUNT;i++) printf(" %.3f",gpu[i]);
    puts(" ms");
    background_join(&v.foliage);
    terrain_clear(v.terrain,r,w);
    jobs_stop(jobs);
    renderer_destroy(r);
    arena_free(&a);
}
int main(int argc,char **argv) {
    if(argc>1 && !strcmp(argv[1],"driver")) {
        memory("Process before DX11");
        ID3D11Device *device=NULL;
        D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        assert(SUCCEEDED(D3D11CreateDevice(NULL,D3D_DRIVER_TYPE_HARDWARE,NULL,
            D3D11_CREATE_DEVICE_BGRA_SUPPORT,&level,1,D3D11_SDK_VERSION,&device,NULL,NULL)));
        memory("DX11 hardware device alone");
        DROP(device);
        return 0;
    }
    memory("Startup");
    valley_bench();
    Arena a;
    assert(arena_init(&a,65536));
    World *w=world_create(&a);
    assert(w);
    double start=cpu_ms();
    for(unsigned i=0;i<1000000;i++) {
        Entity e=spawn(w,(Vec3){i,0,0});
        assert(e.id==i && alive(w,e));
    }
    Jobs *workers=jobs_create(&a,4);
    assert(workers);
    double created=cpu_ms();
    assert(update_transforms(w) && archetype(w,POSITION).count==1000000);
    assert(w->global[999999].position.x==999999);
    double synced=cpu_ms();
    for(unsigned i=0;i<10;i++) assert(update_transforms(w) && !w->recomputed);
    printf("Million ECS: spawn %.2f initial %.2f cached %.2f ms\n",
           created-start,synced-created,(cpu_ms()-synced)/10);
    double parallel=cpu_ms();
    for(unsigned i=0;i<10;i++) assert(update_transforms_parallel(w,workers) && !w->recomputed);
    printf("Four-worker cached transforms %.2f ms\n",(cpu_ms()-parallel)/10);
    Entity root={999999,w->generation[999999]},child={0,w->generation[0]};
    assert(set_parent(w,child,root));
    w->local[root.id].position.x=5;
    assert(update_transforms_parallel(w,workers) && w->recomputed==2 && w->global[0].position.x==5);
    w->local[root.id].scale.y=NAN;
    assert(!update_transforms_parallel(w,workers));
    jobs_stop(workers);
    memory("Million ECS");
    arena_free(&a);
    return arena_check()?0:1;
}
