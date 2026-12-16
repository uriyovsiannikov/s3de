#include "effects.h"
#include <windows.h>
static void settle(Regions *p,Renderer *r,World *w,GlobalPoint eye) {
    for(int i=0;i<5000;i++) {
        assert(regions_tick(p,r,w,eye));
        if(!regions_busy(p)) return;
        Sleep(1);
    }
    assert(false);
}
void test_regions(Renderer *r,World *w) {
    world_reset(w);
    Arena a;
    assert(arena_init(&a,2*1024*1024));
    Regions *p=regions_create(&a,123);
    GlobalPoint eye={1e10+.125,24,-1e10-.125};
    settle(p,r,w,eye);
    unsigned homes=0;
    for(unsigned i=0;i<w->capacity;i++) if(w->mask[i]&COLLIDER) {
        Vec3 half=w->body[i].half,size=w->box[i].size;
        assert(half.x==size.x && half.y==size.y && half.z==size.z);
        homes++;
    }
    assert(homes);
    Vec3 local=regions_local(p,eye);
    assert(local.x==.125f && local.z==127.875f);
    Entity marker=spawn(w,local);
    GlobalPoint next=eye; next.x+=128;
    settle(p,r,w,next);
    assert(w->local[marker.id].position.x==-127.875f);
    LandSample before=regions_sample(p,eye.x,eye.z);
    assert(regions_edit(p,(LandEdit){eye.x,eye.z,10,-4}));
    assert(regions_save(p,L"out/delta.s3save"));
    Regions *copy=regions_create(&a,0);
    assert(regions_load(copy,L"out/delta.s3save"));
    assert(fabsf(regions_sample(copy,eye.x,eye.z).height-before.height+4)<.00001f);
    settle(p,r,w,eye);
    assert(render_camera(r,w,NULL,(Camera){regions_local(p,eye),0,-.8f}));
    regions_clear(p,r,w);
    assert(world_sync(w) && !w->groups.render_count && alive(w,marker));
    arena_free(&a);
    puts("Region streaming and double precision rebasing OK");
}
