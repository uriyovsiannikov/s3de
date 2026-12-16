#pragma once
#include "s3de/terrain.h"
#include "s3de/background.h"

enum { SIDE=16, ROW=SIDE+1, GRID=ROW*ROW, VERTS=GRID+4*ROW,
       INDICES=(SIDE*SIDE+4*SIDE)*6, MAX_TILES=256 };
typedef struct { int x,z,size; } Tile;
typedef struct { Tile tile; Entity entity; unsigned mesh; bool keep; } Resident;
typedef struct { Tile tile; MeshVertex vertices[VERTS]; } Patch;
struct Terrain {
    HeightFn height;
    void *context;
    Background worker;
    Resident live[MAX_TILES],staged[MAX_TILES];
    unsigned ready;
    bool active;
    unsigned count,generated;
    unsigned indices[INDICES];
    unsigned pool[MAX_TILES],pooled;
    Patch pending[MAX_TILES];
};
void terrain_indices(unsigned *);
void terrain_build(void *,unsigned);
bool terrain_plan(Terrain *,Vec3);
bool terrain_publish(Terrain *,Renderer *,World *,unsigned budget);
