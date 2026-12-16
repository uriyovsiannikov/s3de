#include "s3de.h"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>

static void count(void *p,GameEvent e) { *(int*)p+=e.value; }
static void tick(void *p,float dt) { *(int*)p+=(int)dt; }
static bool level(World *w,Camera *c,void *context) {
    c->yaw=1;
    return spawn(w,(Vec3){0}).id==0 && context;
}
static void modules(void) {
    GameModule m={0};
    float time=0;
    assert(module_refresh(&m,L"out/test1.dll",sizeof(time)));
    assert(!module_refresh(&m,L"out/test1.dll",2));
    m.step(&time,1);
    assert(!module_refresh(&m,L"out/test2.dll",2));
    m.step(&time,1);
    assert(module_refresh(&m,L"out/test2.dll",sizeof(time)));
    m.step(&time,1);
    module_close(&m);
    assert(time==4 && !m.handle);
    assert(save_write(L"out/test.save",3,&time,sizeof(time)));
    time=0;
    assert(!save_read(L"out/test.save",2,&time,sizeof(time)) && !time);
    assert(save_read(L"out/test.save",3,&time,sizeof(time)) && time==4);
}
void test_game(World *w) {
    unsigned a[19]={0},b[19]={0};
    for(unsigned i=0;i<19;i++) {
        b[i]=1;
        assert(!signatures_equal(a,b,19,S3_SSE2) && !signatures_equal(a,b,19,simd_path()));
        b[i]=0;
    }
    Entity ids[2];
    PrefabNode nodes[2]={{.parent=CAPACITY},{.mask=LIGHT}};
    nodes[0].local=nodes[1].local=transform_at((Vec3){0});
    assert(instantiate(w,nodes,2,(Vec3){1,2,3},ids) && update_transforms(w));
    assert(w->global[ids[1].id].position.y==2 && archetype(w,POSITION|LIGHT).count==1);
    assert(update_transforms(w) && !w->recomputed);
    w->local[ids[0].id].position.y=7;
    assert(update_transforms(w) && w->recomputed==2 && w->global[ids[1].id].position.y==7);
    w->mask[ids[1].id]=POSITION;
    assert(world_sync(w) && archetype(w,POSITION).count==2 && !w->groups.light_count);
    Scenes s={0};
    Camera c={0};
    s.slots[2].build=level;
    assert(!scene_switch(&s,2,w,&c) && !c.yaw && alive(w,ids[0]));
    s.slots[2].context=w;
    assert(scene_switch(&s,2,w,&c) && c.yaw==1 && !alive(w,ids[0]));
    world_reset(w);
    Events bus={0};
    Timers timers={0};
    States states={0};
    int n=0;
    assert(event_listen(&bus,(Listener){1,count,&n}));
    unsigned id=timer_start(&timers,.25,.5,(GameEvent){1,0,3});
    for(int i=0;i<EVENT_CAPACITY;i++) assert(event_send(&bus,(GameEvent){0}));
    timers_tick(&timers,.25,&bus);
    assert(event_dispatch(&bus)==EVENT_CAPACITY);
    timers_tick(&timers,0,&bus);
    assert(event_dispatch(&bus)==1 && n==3 && timer_cancel(&timers,id));
    assert(state_push(&states,(GameState){.tick=tick,.context=&n}));
    assert(state_push(&states,(GameState){0}));
    state_tick(&states,1);
    assert(state_pop(&states));
    state_tick(&states,1);
    assert(n==4);
    Controls input={0};
    unsigned char keys[256]={0};
    assert(input_bind(&input,2,'X',32));
    input_sample(&input,keys,32);
    assert(input.pressed==4);
    keys['X']=128;
    input_sample(&input,keys,0);
    assert(!input.pressed && input.held==4);
    modules();
    puts("Game, hot reload, SIMD and archetypes OK");
}
