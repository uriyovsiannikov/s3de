#pragma once
#include "s3de/particles.h"

typedef struct { Vec3 position; float radius; Vec3 color; float fade; } Spark;
typedef struct { Vec3 velocity; float age,lifetime; } Motion;
struct Particles {
    Spark *sparks;
    Motion *motion;
    unsigned count,capacity,seed;
};
