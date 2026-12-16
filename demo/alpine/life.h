#pragma once
#include "alpine.h"

enum { DEER=6, CRATES=4 };
typedef struct {
    Entity root,head,limbs[4],parts[32];
    unsigned count;
    float phase;
} Figure;
typedef struct {
    Figure figure;
    Vec3 goal,points[64];
    NavPath path;
    float wait;
    bool fleeing;
} Deer;
typedef struct {
    Valley *valley;
    Figure player;
    Vec3 feet,velocity;
    float vertical,accumulator,time,step_timer,bird_timer;
    bool grounded,flying,first_person;
    NavMesh *nav;
    Agent agents[DEER];
    Deer herd[DEER];
    RigidBody bodies[CRATES];
    Entity crates[CRATES];
    Physics *obstacles;
    Audio *audio;
    AudioDevice *device;
} Life;

bool figure_build(World *,Figure *,bool deer);
void figure_show(World *,Figure *,bool visible);
void figure_walk(World *,Figure *,float speed,float dt);

bool herd_create(Life *,Arena *,World *);
void herd_step(Life *,World *,float dt);

void player_reset(Life *,Camera *);
void player_step(Life *,World *,Camera *,Vec3 walk,bool jump,float dt);

bool props_create(Life *,Arena *,World *);
bool props_step(Life *,World *,Jobs *,float dt);

void ambience_start(Life *,Arena *);
void ambience_tick(Life *,Camera,float dt);
