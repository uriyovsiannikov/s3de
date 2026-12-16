#include "s3de.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

static float sample(float x,float z,void *context) {
    (void)context;
    return x>6 && z>6?10:0;
}
static BehaviorStatus condition(void *context,float dt) {
    (void)dt;
    return *(unsigned*)context?AI_SUCCESS:AI_FAILURE;
}
static BehaviorStatus move(void *context,float dt) {
    (void)context;
    return dt>0?AI_RUNNING:AI_SUCCESS;
}
void test_ai(void) {
    Arena a;
    assert(arena_init(&a,65536));
    NavMesh *m=nav_build(&a,(NavSettings){.width=8,.depth=8,.cell=1,.min_y=-1,.max_slope=.6f},sample,NULL);
    Vec3 points[64],waypoint,start={.4f,0,2.4f},goal={6.4f,0,2.4f};
    NavPath path={.points=points,.capacity=64};
    assert(m && !nav_walkable(m,(Vec3){6.8f,0,6.8f}));
    assert(nav_path(m,start,goal,&path) && path.count==1);
    unsigned old=path.revision;
    for(unsigned z=0;z<5;z++) assert(nav_block(m,3,z,true));
    assert(!nav_clear(m,start,goal));
    assert(nav_follow(m,&path,start,goal,.1f,&waypoint) && path.count>1 && path.revision!=old);
    Vec3 p=start;
    for(unsigned i=0;i<path.count;i++) {
        assert(nav_clear(m,p,points[i]));
        p=points[i];
    }
    assert(p.x==goal.x && p.z==goal.z);
    for(unsigned z=5;z<8;z++) assert(nav_block(m,3,z,true));
    assert(!nav_follow(m,&path,start,goal,.1f,&waypoint));
    Agent agents[2]={{{2.7f,0,2},{0},0},{{2.7f,0,2.2f},{0},1}};
    Vec3 v=agent_steer(m,agents,2,0,(Flock){goal,2,1,1,1});
    assert(v.z<0 && nav_clear(m,agents[0].position,vadd(agents[0].position,vscale(v,.45f))));
    agents[1].position.z=5;
    agents[1].velocity=(Vec3){0,0,1};
    Flock group={goal,2,1,.4f,.4f};
    Vec3 other=agent_steer(NULL,agents,2,0,group);
    agents[1].group=0;
    Vec3 same=agent_steer(NULL,agents,2,0,group);
    assert(same.z>other.z+.5f);
    Perception sense={.forward={1,0,0},.range=5,.cosine=.8f,.hearing=10};
    unsigned flags=perceive(sense,(Vec3){4,0,0},.5f,NULL);
    assert(flags==(SENSE_VISIBLE|SENSE_HEARD));
    World *world=world_create(&a);
    Entity wall=spawn(world,(Vec3){2,0,0});
    world->mask[wall.id]|=COLLIDER;
    Physics *physics=physics_create(&a,world);
    assert(physics && perceive(sense,(Vec3){3.5f,0,0},1,physics)==SENSE_HEARD);
    Behavior leaves[]={{.action=condition},{.action=move}};
    Behavior tree={.kind=AI_SEQUENCE,.children=leaves,.count=2};
    assert(behavior_tick(&tree,&flags,.1f)==AI_RUNNING);
    flags=perceive(sense,(Vec3){-4,0,0},0,NULL);
    assert(behavior_tick(&tree,&flags,.1f)==AI_FAILURE);
    tree.kind=AI_SELECTOR;
    assert(behavior_tick(&tree,&flags,.1f)==AI_RUNNING);
    arena_free(&a);
    puts("NavMesh, A-star, dynamic replanning, perception and behavior trees OK");
}
