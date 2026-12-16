#pragma once
#include "mesh.h"

typedef struct { Vec3 position; float size; Vec3 color; float yaw; } Placement;
enum { POPULATIONS=8 };
bool population_set(Renderer *,unsigned slot,const MeshVertex *,unsigned nv,
                    const unsigned *indices,unsigned ni,const Placement *,unsigned count);
// Replace placements for a resident population without changing its size.
bool population_place(Renderer *,unsigned slot,const Placement *,unsigned count);
void population_clear(Renderer *,unsigned slot);

// Opt in after population_set. Vertex V stores flexibility from zero to one.
bool population_foliage(Renderer *,unsigned slot,bool enabled);

bool geometry_cook(const wchar_t *path,const MeshVertex *,unsigned nv,const unsigned *indices,unsigned ni);

typedef struct GeometryStream GeometryStream;
// Keep the arena and placements alive through geometry_close. Pump on the render thread.
// Returns resident levels, zero while pending, or -1 on failure. Closing leaves GPU data intact.
GeometryStream *geometry_open(Arena *,const wchar_t *,const Placement *,unsigned count,float pixel_error);
int geometry_pump(GeometryStream *,Renderer *,unsigned slot,unsigned target_levels);
void geometry_close(GeometryStream *);
