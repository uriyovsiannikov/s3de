#pragma once
#include "document.h"
typedef struct {
    Arena memory;
    Physics *physics;
    Events events;
    Script *programs[OBJECTS];
    Fiber *fibers[OBJECTS];
    Stage *stage;
    const Document *document;
    float accumulator;
    unsigned tick;
} Simulation;
bool sim_start(Simulation *,Stage *,const Document *);
bool sim_step(Simulation *,float);
void sim_end(Simulation *);
Environment environment(const Document *,float);
bool scene_render(Stage *,const Document *,Simulation *,Camera,float,bool,bool);
void generated_key(Stage *,unsigned);
void generated_look(Stage *,int,int);
