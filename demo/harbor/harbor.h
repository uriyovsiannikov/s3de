#pragma once
#include "s3de.h"

enum { PINE_COUNT=36*113, FLOATS=12 };
typedef struct {
    Arena *arena,streams;
    size_t probe_mark;
    Renderer *gpu;
    World *world;
    Jobs *jobs;
    Resources *assets;
    Resource light;
    Regions *land;
    Physics *physics;
    Probes *grid;
    Placement *trees;
    GeometryStream *stream;
    unsigned wood,levels,frame,beacon,first_authored;
    Entity boats[FLOATS];
    RigidBody hulls[FLOATS];
    Script *script;
    Fiber *pulse;
    Camera camera;
    float time,accumulator;
    float last_emission;
    unsigned bounces;
    bool night,last_night;
} Harbor;

bool harbor_path(wchar_t *,const wchar_t *);
bool harbor_assets(Harbor *);
bool harbor_forest(Harbor *);
bool harbor_wood(Harbor *);
bool harbor_build(Harbor *);
bool harbor_motion(Harbor *,float);
bool harbor_create(Harbor *,Arena *,Renderer *,World *,Jobs *);
bool harbor_frame(Harbor *,float);
void harbor_destroy(Harbor *);
Camera harbor_view(void);
bool harbor_update(Harbor *,float);
