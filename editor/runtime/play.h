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
