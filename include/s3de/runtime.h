#pragma once
#include "stage.h"
typedef struct {
    Arena memory;
    Physics *physics;
    Events events;
    Script *programs[OBJECTS];
    Fiber *fibers[OBJECTS];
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
    void (*look)(Stage *,int,int);
} StageDriver;
bool sim_start(Simulation *,Stage *,const Document *);
bool sim_step(Simulation *,float);
void sim_end(Simulation *);
Environment environment(const Document *,float);
bool scene_render(Stage *,const Document *,Simulation *,Camera,float,bool,bool);
void generated_key(Stage *,unsigned);
void generated_look(Stage *,int,int);
