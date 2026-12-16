#pragma once
#include "mesh.h"

typedef struct Particles Particles;
typedef struct {
    Vec3 position,velocity,color;
    float spread,radius,lifetime,rate;
    double remainder;
} Emitter;

Particles *particles_create(Arena *,unsigned capacity,unsigned seed);
unsigned particles_count(const Particles *);
unsigned particles_burst(Particles *,const Emitter *,unsigned count);
unsigned particles_emit(Particles *,Emitter *,float seconds);
void particles_step(Particles *,float seconds,Vec3 acceleration);
void particles_clear(Particles *);
// Submit a snapshot of one pool for the next frame.
bool particles_submit(Renderer *,const Particles *);
