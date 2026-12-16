#pragma once
#include "physics.h"

typedef struct Probes Probes;
typedef struct { Vec3 origin; float step; unsigned x,y,z; } ProbeGrid;
typedef struct { Vec3 sky,sun,sun_color; float history; } ProbeLight;
Probes *probes_create(Arena *,ProbeGrid);
// Synchronizes collider transforms and traces a new bounce. Call between simulation and rendering.
bool probes_step(Probes *,Physics *,Jobs *,ProbeLight);
Vec3 probe_radiance(const Probes *,Vec3 point,Vec3 direction);
bool renderer_probes(Renderer *,const Probes *,float diffuse,float specular);
