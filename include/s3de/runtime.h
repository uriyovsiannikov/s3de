#pragma once
#include "stage.h"
#include "project.h"
typedef struct {
    Arena memory,level;
    ScriptHost host;
    struct GameAudio *audio;
    Character body;
    bool walking,jump_down;
    const Project *project;
    unsigned active;
    Physics *physics;
    Events events;
    Script *programs[OBJECTS];
    Fiber *fibers[OBJECTS];
    unsigned scripted[OBJECTS],instances;
    unsigned sources[OBJECTS],unique;
    Stage *stage;
    const Document *document;
    Vec3 gravity;
    float accumulator;
    unsigned tick;
} Simulation;
typedef struct StageDriver {
    bool (*reset)(Stage *,const Document *);
    void (*close)(Stage *);
    void (*start)(Simulation *);
    bool (*frame)(Stage *,Simulation *,Camera,float,bool,bool);
    void (*key)(Stage *,unsigned);
    Camera *(*camera)(Stage *);
} StageDriver;
bool sim_start(Simulation *,Stage *,const Document *);
bool sim_step(Simulation *,float);
void sim_end(Simulation *);
Environment environment(const Document *,float);
bool scene_render(Stage *,const Document *,Simulation *,Camera,float,bool,bool);
void generated_key(Stage *,unsigned);
Vec3 camera_move(Camera *,const bool keys[256],float dt,bool walk);
bool camera_step(Simulation *);
void game_look(Simulation *,int,int);
bool game_begin(Simulation *,Stage *,const Document *,const Project *,unsigned active);
bool game_frame(Simulation *,Camera view,float dt,bool controlled,bool game);
