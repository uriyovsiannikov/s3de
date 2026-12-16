#include "harbor.h"
bool harbor_motion(Harbor *h,float dt) {
    h->accumulator+=dt;
    RigidScene scene={.bodies=h->hulls,.count=FLOATS,.gravity={0,-9.81f,0}};
    while(h->accumulator>=PHYSICS_DT) {
        h->time+=PHYSICS_DT;
        for(unsigned i=0;i<FLOATS;i++) {
            RigidBody *b=h->hulls+i;
            float wave=.085f*sinf(h->time*2+i);
            if(!buoyancy_step(b,wave,1000,9.81f,160,PHYSICS_DT)) return false;
        }
        if(!rigid_step(&scene,NULL,PHYSICS_DT)) return false;
        h->accumulator-=PHYSICS_DT;
    }
    for(unsigned i=0;i<FLOATS;i++) {
        Transform *t=h->world->local+h->boats[i].id;
        Vec3 p=h->hulls[i].shape.center;
        t->position=regions_local(h->land,(GlobalPoint){p.x,p.y,p.z});
        t->rotation=h->hulls[i].shape.rotation;
    }
    if(dt>0 && script_tick(h->pulse,dt,32)==VM_ERROR) return false;
    float intensity=h->world->material[h->beacon].emission;
    h->world->light[h->beacon].color=vscale((Vec3){1,.55f,.13f},intensity);
    return true;
}
