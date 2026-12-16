#pragma once
#include "s3de.h"

typedef struct {
    Character body;
    bool walking,jump;
    float accumulator;
} Player;

static inline void toggle_walk(Player *p,Camera camera) {
    bool enter=!p->walking;
    *p=(Player){.walking=enter};
    p->body.half=(Vec3){.3f,.9f,.3f};
    p->body.center=vadd(camera.position,(Vec3){0,-.7f,0});
}
static inline void advance_player(Player *p,Camera *camera,Physics *physics,Vec3 walk,float dt) {
    if(!p->walking) return;
    p->accumulator+=dt;
    while(p->accumulator>=PHYSICS_DT) {
        if(!character_step(physics,&p->body,walk,p->jump?6:0,12)) {
            p->walking=false;
            return;
        }
        p->jump=false;
        p->accumulator-=PHYSICS_DT;
        if(p->body.center.y < -15) {
            p->body.center=(Vec3){0,2,-6};
            p->body.velocity=(Vec3){0};
        }
    }
    camera->position=vadd(p->body.center,(Vec3){0,.7f,0});
}
