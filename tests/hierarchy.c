#include "s3de.h"
#undef NDEBUG
#include <assert.h>

void test_hierarchy(World *w) {
    Entity child=spawn(w,(Vec3){1,0,0});
    Entity parent=spawn(w,(Vec3){0,0,5});
    w->local[parent.id].scale=(Vec3){2,3,4};
    w->local[parent.id].rotation=axis_angle((Vec3){0,1,0},1.57079633f);
    assert(set_parent(w,child,parent));
    assert(!set_parent(w,parent,child));
    assert(!set_parent(w,child,child));
    assert(update_transforms(w));
    Vec3 p=w->global[child.id].position;
    assert(fabsf(p.x)+fabsf(p.z-3)<.00001f);
    despawn(w,parent);
    Entity next=spawn(w,(Vec3){0});
    assert(next.id==parent.id && !set_parent(w,child,parent));
    assert(update_transforms(w) && w->global[child.id].position.x==1);
    world_reset(w);
    Entity first=spawn(w,(Vec3){0,1,0}),last=first;
    assert(!alive(w,child));
    for(unsigned i=1;i<CAPACITY;i++) {
        Entity node=spawn(w,(Vec3){0,1,0});
        assert(set_parent(w,last,node));
        last=node;
    }
    assert(!set_parent(w,last,first));
    assert(update_transforms(w) && w->global[first.id].position.y==CAPACITY);
    w->parent[last.id]=first;
    assert(!update_transforms(w));
    world_reset(w);
}
