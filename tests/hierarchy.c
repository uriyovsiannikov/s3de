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

void test_parent_render(World *w,Renderer *r,Jobs *jobs) {
    world_reset(w);
    Entity root=spawn(w,(Vec3){0,0,9});
    Entity box=spawn(w,(Vec3){3,0,0});
    Entity lamp=spawn(w,(Vec3){4,0,0});
    w->local[root.id].rotation=axis_angle((Vec3){0,1,0},1.57079633f);
    w->local[root.id].scale=(Vec3){2,1,1};
    w->mask[box.id]|=BOX;
    w->box[box.id].size=(Vec3){.3f,.3f,.3f};
    w->mask[lamp.id]|=LIGHT;
    w->light[lamp.id]=(Light){{0,3,0},4};
    assert(set_parent(w,box,root) && set_parent(w,lamp,root));
    unsigned lit,unlit;
    assert(render(r,w,jobs,(Vec3){0}) && renderer_probe(r,&lit));
    assert(set_parent(w,lamp,ENTITY_NONE));
    assert(render(r,w,jobs,(Vec3){0}) && renderer_probe(r,&unlit));
    assert(((lit>>8)&255)>220 && ((unlit>>8)&255)<150);
    assert(set_parent(w,box,ENTITY_NONE));
    assert(render(r,w,jobs,(Vec3){0}) && renderer_stats(r).visible==0);
}
