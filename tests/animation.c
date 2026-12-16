#include "effects.h"
#include "../src/animation/model.h"

void test_glb(Arena *);
void test_animation(Renderer *r,World *w) {
    Arena a;
    assert(arena_init(&a,256*1024));
    test_glb(&a);
    const wchar_t *path=L"assets/moth.gltf";
    assert(!animation_load(&a,path,3) && a.used==0);
    AnimatedModel *m=animation_load(&a,path,0);
    assert(m && animation_count(m)==1 && animation_duration(m,0)==1.2f);
    AnimatedModel *packed=animation_open(&a,L"out/assets/moth.s3rig");
    assert(packed && animation_sample(packed,0,.3f,false));
    unsigned n;
    const MeshVertex *v=animation_vertices(m,&n);
    assert(v && n==120 && fabsf(v[0].position.x-(.2f-.02f*sinf(.9f)))<.0001f);
    Vec3 folded=v[1].position;
    AnimatedModel *copy=animation_instance(&a,m);
    assert(copy && copy->clips==m->clips && copy->mesh.vertices==m->mesh.vertices);
    unsigned mesh=animation_upload(r,m);
    assert(mesh<MAX_MESHES && !animation_update(r,0,m));
    world_reset(w);
    unsigned id=block(w,(Vec3){0,0,3},(Vec3){1,1,1});
    w->mesh[id]=mesh;
    w->material[id].emission=2;
    Camera cam={.position={1.18f,.68f,0}};
    RenderSettings settings=render_defaults();
    settings.bloom=0;
    unsigned before=red_pixel(r,w,cam,settings);
    assert(animation_sample(m,0,.15f,false));
    assert(fabsf(v[0].position.y-.153125f)<.0001f);
    assert(fabsf(v[1].position.x-(.2f+.65f*cosf(.425f)))<.0001f);
    assert(animation_sample(m,0,.3f,false) && animation_update(r,mesh,m));
    assert(animation_vertices(copy,NULL)[1].position.z==folded.z);
    for(unsigned i=0;i<n;i++) assert(v[i].position.x==animation_vertices(packed,NULL)[i].position.x);
    unsigned after=red_pixel(r,w,cam,settings);
    printf("Skinning WARP red %u -> %u\n",before,after);
    fflush(stdout);
    assert(before<80 && after>180);
    Vec3 saved=v[1].position;
    assert(animation_pose(m,0,0,false) && animation_gpu(r,mesh,m));
    assert(v[1].position.x==saved.x && red_pixel(r,w,cam,settings)==before);
    assert(animation_pose(m,0,.3f,false) && animation_gpu(r,mesh,m));
    assert(red_pixel(r,w,cam,settings)==after);
    puts("GPU and CPU skinning reference pixels match");
    assert(animation_sample(m,0,1.2f,true));
    assert(fabsf(v[1].position.z-folded.z)<.0001f);
    assert(!animation_sample(m,1,0,false) && !animation_sample(m,0,NAN,true));
    assert(renderer_settings(r,render_defaults()));
    world_reset(w);
    arena_free(&a);
}
