#include "life.h"

typedef struct { Life *life; unsigned id; Vec3 direction; float speed; } Decision;

static BehaviorStatus alarm(void *context,float dt) {
    (void)dt;
    Decision *d=context;
    Life *l=d->life;
    Agent agent=l->agents[d->id];
    Perception sense={.position=agent.position,.forward=agent.velocity,.range=5,.hearing=7,.cosine=-.35f};
    float noise=dot3(l->velocity,l->velocity)>1?1:.4f;
    if(!perceive(sense,l->feet,noise,l->obstacles)) return AI_FAILURE;
    Vec3 away=unit3(vadd(agent.position,vscale(l->feet,-1)));
    Deer *deer=l->herd+d->id;
    deer->goal=vadd(agent.position,vscale(away,7));
    deer->wait=1.6f;
    deer->fleeing=true;
    return AI_SUCCESS;
}
static BehaviorStatus graze(void *context,float dt) {
    Decision *d=context;
    Life *l=d->life;
    Deer *deer=l->herd+d->id;
    deer->wait-=dt;
    if(deer->wait>0) return AI_RUNNING;
    deer->fleeing=false;
    float t=l->time*.43f+d->id*2.39f;
    deer->goal=(Vec3){9*sinf(t),0,-39+6*cosf(t*1.41f)};
    deer->wait=5+d->id*.65f;
    return AI_SUCCESS;
}
bool herd_create(Life *l,Arena *a,World *w) {
    NavSettings config={{-22,0,-59},44,38,1,.6f,1.1f};
    l->nav=nav_build(a,config,alpine_height,&l->valley->seed);
    if(!l->nav) return false;
    for(unsigned i=0;i<DEER;i++) {
        Deer *d=l->herd+i;
        if(!figure_build(w,&d->figure,true)) return false;
        d->path=(NavPath){.points=d->points,.capacity=64};
        d->goal=(Vec3){-6+2.35f*i,0,-38+(i%3)*1.6f};
        d->wait=i*.86f;
        l->agents[i]=(Agent){.position=d->goal,.group=i/3};
    }
    return true;
}
void herd_step(Life *l,World *w,float dt) {
    Behavior choices[]={{.action=alarm},{.action=graze}};
    Behavior tree={.kind=AI_SELECTOR,.children=choices,.count=2};
    Vec3 velocity[DEER]={0};
    for(unsigned i=0;i<DEER;i++) {
        Decision decision={.life=l,.id=i};
        behavior_tick(&tree,&decision,dt);
        Deer *d=l->herd+i;
        Vec3 p=l->agents[i].position,next;
        if(hypotf(d->goal.x-p.x,d->goal.z-p.z)<.5f) continue;
        if(!nav_follow(l->nav,&d->path,p,d->goal,.55f,&next)) {
            d->wait=0;
            d->goal=p;
            continue;
        }
        Flock flock={next,d->fleeing?5.4f:1.28f,1.15f,.12f,.09f};
        velocity[i]=agent_steer(l->nav,l->agents,DEER,i,flock);
    }
    for(unsigned i=0;i<DEER;i++) {
        Figure *f=&l->herd[i].figure;
        Agent *a=l->agents+i;
        Vec3 v=a->velocity=velocity[i];
        Vec3 p=vadd(a->position,vscale(v,dt));
        p.y=alpine_height(p.x,p.z,&l->valley->seed);
        Transform *root=w->local+f->root.id;
        root->position=a->position=p;
        float speed=sqrtf(dot3(v,v));
        if(speed>0) root->rotation=axis_angle((Vec3){0,1,0},atan2f(v.x,v.z));
        figure_walk(w,f,speed,dt);
        float tilt=speed?.06f*sinf(f->phase):.6f+.34f*sinf(l->time*2+i);
        w->local[f->head.id].rotation=axis_angle((Vec3){1,0,0},tilt);
    }
}
