#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/runtime.h"

Vec3 camera_move(Camera *c,const bool k[256],float dt,bool walk) {
    c->yaw+=(k[VK_RIGHT]-k[VK_LEFT])*dt*1.6f;
    c->pitch=fmaxf(-1.55f,fminf(1.55f,c->pitch+(k[VK_UP]-k[VK_DOWN])*dt*1.6f));
    Vec3 d={k['D']-k['A'],0,k['W']-k['S']};
    if(walk) return vscale(rotate3(axis_angle((Vec3){0,1,0},c->yaw),unit3(d)),k[VK_SHIFT]?8:4);
    d=rotate3(orientation(*c),d);
    d.y+=k['E']-k['Q'];
    c->position=vadd(c->position,vscale(unit3(d),dt*(k[VK_SHIFT]?21:7)));
    return (Vec3){0};
}
bool camera_step(Simulation *s) {
    ScriptHost *h=&s->host;
    bool walk=h->controller==2;
    if(walk && !s->walking) {
        s->body=(Character){.half={.3f,.9f,.3f},.center=vadd(h->camera.position,(Vec3){0,-.7f,0})};
    }
    s->walking=walk;
    if(!h->controller) return true;
    Vec3 move=camera_move(&h->camera,h->keys,PHYSICS_DT,walk);
    if(walk) {
        float jump=h->keys[VK_SPACE] && !s->jump_down?6:0;
        if(!character_step(s->physics,&s->body,move,jump,fabsf(s->gravity.y))) return false;
        h->camera.position=vadd(s->body.center,(Vec3){0,.7f,0});
    }
    s->jump_down=h->keys[VK_SPACE];
    return true;
}
