#include "s3de.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

void test_growth(Renderer *r,Jobs *jobs) {
    ArenaStats before=arena_stats();
    Arena a;
    assert(arena_init(&a,1024*1024));
    World *w=world_create_limit(&a,8193);
    Physics *p=physics_create(&a,w);
    assert(p && arena_budget(arena_stats().bytes));
    Transform *base=w->local;
    assert(!world_reserve(w,8193) && arena_budget(0));
    Entity parent=ENTITY_NONE;
    for(unsigned i=0;i<8193;i++) {
        Entity e=spawn(w,(Vec3){i==8192?0:100+i,0,4});
        assert(e.id==i);
        if(i==4096) parent=e;
        w->mask[i]|=BOX|COLLIDER;
    }
    assert(w->local==base && spawn(w,(Vec3){0}).id==UINT32_MAX);
    assert(set_parent(w,(Entity){1,w->generation[1]},parent));
    Camera c={0};
    const wchar_t *path=L"out\\wide.s3scene";
    assert(scene_save(path,w,c));
    World *copy=world_create(&a);
    assert(copy && scene_load(path,copy,&c,NULL));
    assert(copy->parent[1].id==4096 && alive(copy,copy->parent[1]));
    assert(physics_sync(p));
    RayHit hit;
    assert(raycast(p,(Vec3){0},(Vec3){0,0,1},10,&hit) && hit.entity.id==8192);
    PrefabNode *nodes=TAKE(&a,PrefabNode,4098);
    Entity *entities=TAKE(&a,Entity,4098);
    assert(nodes && entities);
    world_reset(w);
    for(unsigned i=0;i<4098;i++) nodes[i]=(PrefabNode){
        .local=transform_at((Vec3){1,0,0}),.parent=i==4097?4096:UINT32_MAX};
    assert(instantiate(w,nodes,4098,(Vec3){0},entities) && update_transforms(w));
    assert(w->global[entities[4097].id].position.x==2);
    size_t world_bytes=arena_stats().bytes-before.bytes;
    renderer_gpu_culling(r,true);
    assert(render_camera(r,copy,jobs,c));
    FrameStats stats=renderer_stats(r);
    assert(stats.submitted==8193 && stats.visible==1 && stats.indirect==2);
    renderer_gpu_culling(r,false);
    size_t expected=arena_stats().bytes-world_bytes;
    arena_free(&a);
    assert(arena_stats().bytes==expected && arena_stats().live==before.live);
    puts("8193 entities, scene, BVH, DX11 staging and arena recovery OK");
}
