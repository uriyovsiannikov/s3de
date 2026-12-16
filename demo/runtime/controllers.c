#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "generated.h"
#include "s3de/runtime.h"

void generated_look(Stage *s,int dx,int dy) {
    if(!s->generated) return;
    Camera *c=&s->generated->camera;
    c->yaw+=dx*.005f;
    c->pitch=fmaxf(-1.55f,fminf(1.55f,c->pitch-dy*.005f));
}
void generated_key(Stage *s,unsigned key) {
    Generated *g=s->generated;
    if(!g) return;
    Life *l=&g->life;
    if(key==VK_SPACE) g->player.jump=true;
    if(key=='C') g->tour=!g->tour;
    if(key=='N') g->harbor.night=!g->harbor.night;
    if(key=='V') l->first_person=!l->first_person;
    if(key=='T') g->valley.time+=37.4f;
    if(key=='R') g->valley.weather+=3.14159265f;
    if(key=='F') {
        if(g->kind==MERIDIAN) toggle_walk(&g->player,g->camera);
        else l->flying=!l->flying;
    }
    if(key==VK_HOME) {
        g->tour=false;
        if(g->kind==ALPINE) player_reset(l,&g->camera);
        if(g->kind==HARBOR) {
            g->camera=harbor_view();
            g->camera.position=regions_local(g->harbor.land,(GlobalPoint){29.7,4.2,23});
        }
    }
}
static Vec3 movement(Camera *c,float dt,bool walk) {
#define DOWN(k) ((GetAsyncKeyState(k)&0x8000)!=0)
    c->yaw+=(DOWN(VK_RIGHT)-DOWN(VK_LEFT))*dt*1.6f;
    c->pitch=fmaxf(-1.55f,fminf(1.55f,c->pitch+(DOWN(VK_UP)-DOWN(VK_DOWN))*dt*1.6f));
    Vec3 d={DOWN('D')-DOWN('A'),0,DOWN('W')-DOWN('S')};
    if(walk) return vscale(rotate3(axis_angle((Vec3){0,1,0},c->yaw),unit3(d)),DOWN(VK_SHIFT)?8:4);
    d=rotate3(orientation(*c),d);
    d.y+=DOWN('E')-DOWN('Q');
    c->position=vadd(c->position,vscale(unit3(d),dt*(DOWN(VK_SHIFT)?21:7)));
    return (Vec3){0};
#undef DOWN
}
static void tour(Harbor *h) {
    float a=h->time*.19f;
    GlobalPoint p={27+4*cosf(a),5+2*sinf(a),29+11*sinf(a)};
    h->camera.position=regions_local(h->land,p);
    h->camera.yaw=atan2f((float)(31-p.x),(float)(47-p.z));
    h->camera.pitch=-.11f;
}
bool scene_render(Stage *s,const Document *d,Simulation *sim,Camera camera,float dt,bool controlled,bool game) {
    World *w=s->world;
    Renderer *r=s->gpu;
    Generated *g=s->generated;
    if(!g) {
        Environment env=environment(d,sim?sim->tick*PHYSICS_DT:0);
        return renderer_environment(r,&env) && render_camera(r,w,s->jobs,camera);
    }
    Life *l=&g->life;
    Vec3 move={0};
    if(sim && controlled && dt>0)
        move=movement(&g->camera,dt,g->kind==ALPINE?!l->flying:g->player.walking);
    if(g->kind==ALPINE) {
        if(sim && dt>0) {
            if(controlled && !g->audio) { ambience_start(l,&g->arena); g->audio=true; }
            player_step(l,w,&g->camera,move,g->player.jump,dt);
            if(!props_step(l,w,s->jobs,dt)) return false;
            herd_step(l,w,dt);
            l->time+=dt;
            ambience_tick(l,g->camera,dt);
        }
        if(!valley_frame(&g->valley,r,w,s->jobs,sim?g->camera:camera,dt)) return false;
    } else if(g->kind==HARBOR) {
        Harbor *h=&g->harbor;
        h->camera=sim?g->camera:harbor_view();
        if(g->tour) tour(h);
        if(!harbor_update(h,dt)) return false;
        if(sim) g->camera=h->camera;
    } else {
        if(!renderer_environment(r,NULL)) return false;
        if(sim && dt>0) {
            g->time+=dt;
            advance_player(&g->player,&g->camera,sim->physics,move,dt);
            animate(w,g->lamps,g->time);
            demo_refresh(r);
        }
        if(sim && !flight_frame(r,w,g->time)) return false;
    }
    g->player.jump=false;
    return render_camera(r,w,s->jobs,sim && game?g->camera:camera);
}
