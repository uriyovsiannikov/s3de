#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "generated.h"
#include "s3de/runtime.h"

Camera *sample_camera(Stage *s) { return &s->generated->camera; }
void sample_key(Stage *s,unsigned key) {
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
static void tour(Harbor *h) {
    float a=h->time*.19f;
    GlobalPoint p={27+4*cosf(a),5+2*sinf(a),29+11*sinf(a)};
    h->camera.position=regions_local(h->land,p);
    h->camera.yaw=atan2f((float)(31-p.x),(float)(47-p.z));
    h->camera.pitch=-.11f;
}
bool sample_frame(Stage *s,Simulation *sim,Camera camera,float dt,bool controlled,bool game) {
    World *w=s->world;
    Renderer *r=s->gpu;
    Generated *g=s->generated;
    Life *l=&g->life;
    Vec3 move={0};
    if(sim && controlled && dt>0 && !sim->host.controller)
        move=camera_move(&g->camera,sim->host.keys,dt,g->kind==ALPINE?!l->flying:g->player.walking);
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
    if(sim && sim->host.controller) g->camera=sim->host.camera;
    g->player.jump=false;
    return render_camera(r,w,s->jobs,sim && game?g->camera:camera);
}
