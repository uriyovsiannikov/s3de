#include "effects.h"

void test_debug(Renderer *r,World *w) {
    assert(renderer_resize(r,132,98));
    assert(renderer_resize(r,131,97));
    world_reset(w);
    unsigned a=block(w,(Vec3){0,0,3},(Vec3){1,1,1});
    unsigned b=block(w,(Vec3){4,0,5},(Vec3){1,1,1});
    w->mask[a]|=COLLIDER;
    w->mask[b]|=COLLIDER;
    Arena temp;
    assert(arena_init(&temp,512*1024));
    Physics *p=physics_create(&temp,w);
    assert(p && debug_reserve(r,64));
    renderer_gpu_culling(r,true);
    unsigned colors[VIEW_COUNT]={0};
    for(unsigned i=0;i<VIEW_COUNT;i++) {
        debug_view(r,(DebugView)i);
        assert(render(r,w,NULL,(Vec3){0}) && renderer_probe(r,&colors[i]));
    }
    assert(colors[VIEW_NORMALS]!=colors[VIEW_FINAL]);
    assert(colors[VIEW_DEPTH]!=colors[VIEW_NORMALS]);
    assert(colors[VIEW_AO]!=colors[VIEW_BLOOM]);
    assert(colors[VIEW_HIZ]==colors[VIEW_DEPTH]);
    assert(debug_physics(r,p,true,false)==2);
    assert(debug_physics(r,p,false,true)==1);
    debug_view(r,VIEW_FINAL);
    assert(debug_screen_line(r,(Vec3){1,48.5f,0},(Vec3){130,48.5f,0},(Vec3){0,1,0}));
    unsigned pixel;
    assert(render(r,w,NULL,(Vec3){0}) && renderer_probe(r,&pixel));
    assert(pixel==0xff00ff00);
    assert(render(r,w,NULL,(Vec3){0}) && renderer_probe(r,&pixel) && pixel==colors[VIEW_FINAL]);
    Timeline t=renderer_timeline(r);
    double sum=0;
    for(unsigned i=0;i<PASS_COUNT;i++) {
        assert(t.cpu[i]>=0 && t.gpu[i]>=0);
        sum+=t.gpu[i];
    }
    assert(t.frame>0 && sum>0);
    renderer_gpu_culling(r,false);
    arena_free(&temp);
    puts("Debug views, CPU/GPU timings and line overlays OK");
}
