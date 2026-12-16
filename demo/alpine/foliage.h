#pragma once
#include "alpine.h"

// Two clusters of 32 triangles for a fir. One cluster per grass tuft.
typedef struct { MeshVertex v[192]; unsigned indices[192],count; } Shape;
void fir(Shape *);
void tuft(Shape *);
