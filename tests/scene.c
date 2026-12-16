#include "../src/scene/record.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

void test_scene(World *w) {
    const wchar_t *file=L"out\\roundtrip.s3scene";
    Camera c={{2,3,4},.2f,.3f};
    assert(scene_save(file,w,c) && scene_load(file,w,&c,NULL));
    Entity a=spawn(w,(Vec3){1,2,3});
    Entity gap=spawn(w,(Vec3){0});
    Entity b=spawn(w,(Vec3){2,3,4});
    despawn(w,gap);
    assert(set_parent(w,a,b));
    w->local[b.id].scale=(Vec3){2,2,2};
    w->mask[a.id]|=BOX|LIGHT;
    w->mask[b.id]|=COLLIDER;
    w->body[b.id]=(Body){{1,2,3},{4,5,6},.5f,.8f};
    w->surface[a.id]=(Surface){.7f,.28f,3,1.4f};
    w->mesh[a.id]=1;
    w->material[a.id]=(Material){2,3,4};
    w->light[a.id]=(Light){{.5f,.3f,1},6};
    assert(scene_save(file,w,c));
    despawn(w,b);
    SceneBindings map={0};
    map.meshes[1]=5;
    map.textures[2]=6;
    map.textures[3]=7;
    c=(Camera){0};
    assert(scene_load(file,w,&c,&map));
    assert(!alive(w,a) && !alive(w,b) && alive(w,w->parent[a.id]));
    assert(w->global[a.id].position.z==10 && c.position.x==2 && c.pitch==.3f);
    assert(w->mesh[a.id]==5 && w->material[a.id].texture==6 && w->light[a.id].radius==6);
    assert(w->body[b.id].velocity.z==6 && w->body[b.id].restitution==.8f);
    Surface s=w->surface[a.id];
    assert(s.metallic==.7f && s.roughness==.28f && s.normal_map==7 && s.normal_scale==1.4f);
    Entity keep=spawn(w,(Vec3){0});
    assert(keep.id==gap.id);
    FILE *f=_wfopen(file,L"rb+");
    assert(f && fseek(f,-1,SEEK_END)==0 && fputc(123,f)!=EOF && fclose(f)==0);
    c.yaw=9;
    assert(!scene_load(file,w,&c,NULL) && alive(w,keep) && c.yaw==9);
    Record cycle={.id=0,.parent=0,.mask=POSITION,.transform=transform_at((Vec3){0})};
    assert(write_binary(file,S3_SCENE,1,0,(Block){&c,sizeof(c)},(Block){&cycle,sizeof(cycle)}));
    assert(!scene_load(file,w,&c,NULL) && alive(w,keep));
    Record legacy={.id=6,.parent=CAPACITY,.mask=POSITION,.transform=transform_at((Vec3){1,2,3})};
    assert(write_binary(file,S3_SCENE,1,0,(Block){&c,sizeof(c)},(Block){&legacy,sizeof(legacy)}));
    assert(scene_load(file,w,&c,NULL) && w->parent[6].id==UINT32_MAX);
    assert(w->global[6].position.y==2);
    world_reset(w);
    puts("Scene round trip and rollback OK");
}
