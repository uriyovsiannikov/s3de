#include "life.h"

static float floor_at(Life *l,Vec3 p) {
    float h=alpine_height(p.x,p.z,&l->valley->seed);
    if(fabsf(p.x-21)<1.65f && p.z< -1.7f && p.z> -15.4f)
        h=fmaxf(h,.14f+fmaxf(1,4.2f+.22f*(p.z+2)/.57f));
    return h;
}
void player_reset(Life *l,Camera *camera) {
    l->feet=(Vec3){-1,0,-45};
    l->feet.y=floor_at(l,l->feet);
    l->grounded=true;
    l->vertical=0;
    l->flying=l->first_person=false;
    *camera=(Camera){.yaw=.17f,.pitch=-.307f};
}
void player_step(Life *l,World *w,Camera *camera,Vec3 walk,bool jump,float dt) {
    figure_show(w,&l->player,!l->first_person && !l->flying);
    l->velocity=walk;
    if(l->flying) {
        camera->position.y=fmaxf(camera->position.y,floor_at(l,camera->position)+1.55f);
        l->feet=camera->position;
        l->feet.y-=1.55f;
        l->vertical=0;
        l->grounded=false;
        return;
    }
    Vec3 next=vadd(l->feet,vscale(walk,dt));
    float h=floor_at(l,next);
    bool dry=h>-.22f || floor_at(l,l->feet)<h;
    if(!dry || h>l->feet.y+.5f) next=l->feet;
    RayHit hit;
    Vec3 chest=vadd(l->feet,(Vec3){0,.95f,0});
    float speed=sqrtf(dot3(walk,walk));
    if(speed && raycast(l->obstacles,chest,walk,speed*dt+.33f,&hit)) next=l->feet;
    if(jump && l->grounded) l->vertical=5.1f;
    l->vertical-=13*dt;
    next.y+=l->vertical*dt;
    h=floor_at(l,next);
    float snap=l->grounded && l->vertical<=0?.18f:0;
    l->grounded=next.y<=h+snap;
    if(l->grounded) { next.y=h; l->vertical=0; }
    l->feet=next;
    Transform *root=w->local+l->player.root.id;
    root->position=next;
    root->rotation=axis_angle((Vec3){0,1,0},camera->yaw);
    figure_walk(w,&l->player,l->grounded?speed:0,dt);
    camera->position=vadd(next,(Vec3){0,1.58f,0});
    if(!l->first_person) {
        camera->position.y+=.46f;
        Vec3 back=rotate3(orientation(*camera),(Vec3){0,0,-1});
        float length=raycast(l->obstacles,camera->position,back,4.5f,&hit)?fmaxf(.1f,hit.distance-.18f):4.5f;
        camera->position=vadd(camera->position,vscale(back,length));
        camera->position.y=fmaxf(camera->position.y,floor_at(l,camera->position)+.42f);
    }
}
