#include "../src/dx11/internal.h"
#include <stdlib.h>

static void populate(World *w) {
    for(unsigned i=0;i<CAPACITY;i++) {
        Vec3 pos={(int)(i%128)-64,(int)((i/128)%32)-16,4+(i/4096)*5};
        Entity e=spawn(w,pos);
        w->mask[e.id]|=BOX;
        w->box[e.id].size=(Vec3){.48f,.48f,.48f};
    }
}
static bool measure(Renderer *r,World *w,Jobs *jobs,bool gpu,FILE *csv) {
    renderer_gpu_culling(r,gpu);
    double total=0,start=cpu_ms();
    unsigned samples=0;
    uint64_t previous=renderer_timeline(r).frame;
    for(unsigned i=0;i<36;i++) {
        Camera c={{0,0,0},.005f*(i%9),0};
        if(!render_camera(r,w,jobs,c)) return false;
        unsigned pixel;
        if(!renderer_probe(r,&pixel)) return false;
        FrameStats s=renderer_stats(r);
        Timeline t=renderer_timeline(r);
        if(s.submitted!=CAPACITY || !s.visible || (gpu && !s.indirect)) return false;
        if(i==7) start=cpu_ms();
        if(i<8 || t.frame<=previous) continue;
        previous=t.frame;
        s=t.stats;
        samples++;
        fprintf(csv,"%s,%llu,%u,%u,%.6f,%.6f",gpu?"indirect":"direct",
                (unsigned long long)t.frame,s.submitted,s.visible,s.gather_ms,s.submit_ms);
        for(unsigned j=0;j<PASS_COUNT;j++) {
            fprintf(csv,",%.6f,%.6f",t.cpu[j],t.gpu[j]);
            total+=t.gpu[j];
        }
        fputc('\n',csv);
    }
    printf("%s: %u objects, %.3f ms synchronized frame, %.3f ms device (%u samples)\n",
        gpu?"indirect":"direct",CAPACITY,(cpu_ms()-start)/28,total/(samples?samples:1),samples);
    return samples>0;
}
int main(int argc,char **argv) {
    bool hardware=argc>1 && !strcmp(argv[1],"gpu");
    puts(hardware?"Hardware D3D11":"WARP software");
    Arena arena;
    if(!arena_init(&arena,32*1024*1024)) return 1;
    World *w=world_create(&arena);
    Jobs *jobs=jobs_create(&arena,4);
    Renderer *r=renderer_offscreen(&arena,320,180,hardware);
    FILE *csv=fopen(hardware?"out/hardware.csv":"out/benchmark.csv","wb");
    bool ok=w && jobs && r && csv;
    if(ok) {
        populate(w);
        fputs("mode,sample,submitted,frustum,gather,submit,shadowCPU,shadowGPU,depthCPU,depthGPU,"
              "lightsCPU,lightsGPU,colorCPU,colorGPU,postCPU,postGPU\n",csv);
        ok=measure(r,w,jobs,false,csv) && measure(r,w,jobs,true,csv);
    }
    if(csv) fclose(csv);
    renderer_destroy(r);
    jobs_stop(jobs);
    arena_free(&arena);
    return ok && arena_check()?0:1;
}
