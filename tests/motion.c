#include "s3de/motion.h"
#include "../src/animation/model.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

static void record(void *data,unsigned event) {
    unsigned *events=data;
    *events=*events*10+event;
}
void test_motion(void) {
    Arena arena;
    assert(arena_init(&arena,4096));
    Node nodes[3]={0};
    unsigned order[]={0,1,2};
    for(unsigned i=0;i<3;i++) {
        nodes[i].parent=i-1;
        nodes[i].rest=transform_at((Vec3){i?1:0,0,0});
    }
    float times[]={0,1};
    Quat keys[]={{{0},1},{{4,0,0},1}};
    Track track={0,TRANSLATION,LINEAR_KEYS,2,times,keys};
    Clip clips[]={{NULL,0,1},{&track,1,1}};
    AnimatedModel m={.nodes=nodes,.node_count=3,.order=order,.clips=clips,.clip_count=2};
    BlendNode tree[]={{.clip=0},{.clip=1},{.branch=true,.a=0,.b=1,.weight=.5f}};
    MotionEvent events[]={{.25f,1},{.75f,2}};
    MotionState states[]={{{tree,1},1,NULL,0},{{tree,3},1,events,2}};
    MotionPlayer *p=motion_create(&arena,&m,states,2,0);
    assert(p && motion_transition(p,1,.5f));
    Vec3 d;
    unsigned seen=0;
    assert(motion_step(p,.25f,&d,record,&seen) && d.x==.25f && seen==1);
    assert(motion_step(p,1,&d,record,&seen) && d.x==2 && seen==121);
    assert(nodes[0].world.position.x==0);
    assert(animation_ik(&m,2,2,(Vec3){1,1,0},16,.001f));
    Affine socket;
    assert(animation_socket(&m,2,transform_at((Vec3){1,0,0}),&socket));
    assert(fabsf(socket.position.y-2)<.002f);
    MeshVertex input={.normal={0,1,0}},out;
    Influence weights={.weight={1}};
    Joint joint={.pose={{1,0,0},{0,1,0},{0,0,1},{0}}};
    m.mesh.vertices=&input;
    m.mesh.nv=1;
    m.influences=&weights;
    m.output=&out;
    m.joints=&joint;
    Vec3 shift={0,0,1};
    MorphTarget target={&shift,NULL,1,.4f};
    assert(animation_morph(&m,&target,1) && out.position.z==.4f);
    assert(animation_skin(&m) && out.position.z==0);
    arena_free(&arena);
    puts("Blend tree, motion events, root motion, IK, socket and morph OK");
}
