#include "life.h"

static bool obstacle(World *w,Vec3 center,Vec3 half) {
    Entity e=spawn(w,center);
    if(!alive(w,e)) return false;
    w->mask[e.id]|=COLLIDER;
    w->body[e.id].half=half;
    return true;
}
bool props_create(Life *l,Arena *arena,World *w) {
    if(!obstacle(w,(Vec3){15,6,4},(Vec3){2.4f,2,2.4f}) ||
       !obstacle(w,(Vec3){26,6,6},(Vec3){2.4f,2,2.4f}) ||
       !obstacle(w,(Vec3){21,9,4},(Vec3){1.9f,5,1.9f})) return false;
    for(unsigned i=0;i<CRATES;i++) {
        Vec3 p={2.2f+i*1.14f,0,-42.25f+(i%2)*.82f};
        p.y=alpine_height(p.x,p.z,&l->valley->seed)+.5f+.45f*i;
        Vec3 half={.41f,.41f,.41f};
        Convex shape={.type=SHAPE_BOX,.half=half,.center=p,.rotation.w=1};
        if(!rigid_init(l->bodies+i,shape,3,(PhysicalMaterial){.82f,.24f})) return false;
        Entity e=l->crates[i]=spawn(w,p);
        if(!alive(w,e)) return false;
        w->mask[e.id]|=BOX|COLLIDER;
        w->body[e.id].half=half;
        w->box[e.id]=(Box){half,0,{.49f,.22f,.054f}};
        for(int s=-1;s<=1;s+=2) {
            Entity band=spawn(w,(Vec3){.28f*s,0,0});
            if(!set_parent(w,band,e)) return false;
            w->mask[band.id]|=BOX;
            w->box[band.id]=(Box){{.043f,.418f,.418f},0,{.095f,.074f,.053f}};
        }
    }
    l->obstacles=physics_create(arena,w);
    return l->obstacles!=NULL;
}
static void block(Life *l,Vec3 p,bool state) {
    if(p.x>=-22 && p.x<22 && p.z>=-59 && p.z< -21)
        nav_block(l->nav,(unsigned)(p.x+22),(unsigned)(p.z+59),state);
}
bool props_step(Life *l,World *w,Jobs *jobs,float dt) {
    RigidScene scene={.bodies=l->bodies,.count=CRATES,.height=alpine_height,
        .height_context=&l->valley->seed,.ground={.8f,.08f},.gravity={0,-9.81f,0}};
    l->accumulator+=dt;
    if(l->accumulator<PHYSICS_DT) return true;
    while(l->accumulator>=PHYSICS_DT) {
        for(unsigned i=0;i<CRATES;i++) {
            RigidBody *b=l->bodies+i;
            Vec3 offset=vadd(b->shape.center,vscale(l->feet,-1));
            if(fabsf(offset.y)<1.6f && hypotf(offset.x,offset.z)<1.15f && dot3(offset,l->velocity)>0)
                rigid_impulse(b,vadd(b->shape.center,(Vec3){0,.15f,0}),vscale(l->velocity,.05f));
        }
        if(!rigid_step(&scene,jobs,PHYSICS_DT)) return false;
        l->accumulator-=PHYSICS_DT;
    }
    bool changed=false;
    for(unsigned i=0;i<CRATES;i++) {
        Vec3 p=w->local[l->crates[i].id].position,q=l->bodies[i].shape.center;
        if(floorf(p.x)!=floorf(q.x) || floorf(p.z)!=floorf(q.z)) {
            block(l,p,false);
            changed=true;
        }
    }
    for(unsigned i=0;i<CRATES;i++) {
        Convex c=l->bodies[i].shape;
        Transform *t=w->local+l->crates[i].id;
        t->position=c.center;
        t->rotation=c.rotation;
        if(changed || !l->time) block(l,c.center,true);
    }
    return physics_sync(l->obstacles);
}
