#pragma once
#include "s3de/probes.h"
typedef struct { Vec3 rgb; float distance; } ProbeFace;
struct Probes {
    ProbeGrid grid;
    unsigned count;
    ProbeFace *faces,*next;
    bool ready;
};
