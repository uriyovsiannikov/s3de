#include "s3de.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

static void increment(void *data,unsigned i) {
    Arena *a=job_scratch();
    assert(a && !a->used && TAKE(a,unsigned,128));
    ((int*)data)[i]++;
}
void test_parent_render(World *,Renderer *,Jobs *);
void test_physics(World *);
void test_surface(Renderer *,World *);
void test_limits(Renderer *);
void test_debug(Renderer *,World *);
void test_culling(Renderer *,World *);
void test_gltf(Renderer *,Arena *);
void test_reload(Renderer *);
void test_catalog(Renderer *);
void test_resources(Renderer *);
void test_hdr(Renderer *,World *);
void test_scene(World *);
void test_hierarchy(World *);
void test_assets(Renderer *,World *,Arena *);
void test_graphics(Renderer *,World *);
void test_math(void);
void test_nature(Renderer *,World *);
void test_outdoor(Renderer *,World *,Jobs *);
void test_stream(Renderer *,World *);
void test_particles(Renderer *,World *);
void test_animation(Renderer *,World *);
void test_ui(Renderer *,World *);
void test_script(World *);
void test_game(World *);
void test_growth(Renderer *,Jobs *);
void test_tasks(Jobs *);
void test_iocp(void);
void test_convex(void);
void test_pairs(void);
void test_rigid(Jobs *);
void test_motion(void);
void test_audio(void);
void test_ai(void);
int main(void) {
    test_math();
    test_ai();
    test_audio();
    test_motion();
    test_convex();
    test_iocp();
    Arena a;
    assert(arena_init(&a,3*1024*1024));
    assert(arena_take(&a,3,1));
    assert((uintptr_t)arena_take(&a,8,64)%64==0);
    assert(!arena_take(&a,SIZE_MAX,8));
    World *w=world_create(&a);
    assert(w);
    test_script(w);
    test_game(w);
    test_hierarchy(w);
    test_scene(w);
    test_physics(w);
    Entity old=spawn(w,(Vec3){0});
    despawn(w,old);
    Entity box=spawn(w,(Vec3){0,0,4});
    despawn(w,old);
    assert(old.id==box.id && alive(w,box) && !alive(w,old));
    Jobs *j=jobs_create(&a,4);
    assert(j);
    test_tasks(j);
    test_pairs();
    test_rigid(j);
    int data[1000]={0};
    for(int k=0;k<100;k++) jobs_run(j,increment,data,1000);
    for(int i=0;i<1000;i++) assert(data[i]==100);
    puts("Arena, ECS, jobs OK");
    Renderer *r=renderer_create(&a,NULL,128,128);
    if(!r) return 1;
    w->mask[box.id]|=BOX;
    w->box[box.id]=(Box){{1,1,1},0,{1,1,1}};
    unsigned dark,lit;
    assert(render(r,w,j,(Vec3){0}) && renderer_probe(r,&dark));
    assert(renderer_resize(r,131,97));
    assert(render(r,w,j,(Vec3){0}) && renderer_probe(r,&dark));
    for(unsigned n=0;n<64;n++) {
        Entity e=spawn(w,(Vec3){n==63?0:100,0,1});
        w->mask[e.id]|=LIGHT;
        w->light[e.id]=(Light){{2,0,0},8};
    }
    assert(render(r,w,j,(Vec3){0}) && renderer_probe(r,&lit));
    printf("WARP center ABGR %08x -> %08x\n",dark,lit);
    fflush(stdout);
    assert((dark&255)>50 && (lit&255)>200 && (lit>>8)==(dark>>8));
    test_graphics(r,w);
    test_assets(r,w,&a);
    test_parent_render(w,r,j);
    test_hdr(r,w);
    test_surface(r,w);
    test_gltf(r,&a);
    test_catalog(r);
    test_resources(r);
    test_reload(r);
    test_culling(r,w);
    test_debug(r,w);
    test_limits(r);
    test_stream(r,w);
    test_particles(r,w);
    test_animation(r,w);
    test_outdoor(r,w,j);
    test_nature(r,w);
    test_ui(r,w);
    test_growth(r,j);
    renderer_destroy(r);
    jobs_stop(j);
    arena_free(&a);
    assert(arena_check() && arena_stats().peak>=3*1024*1024);
    return 0;
}
