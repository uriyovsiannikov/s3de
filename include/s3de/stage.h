#pragma once
#include "s3de.h"

#include "s3de/document.h"
typedef struct {
    World *world;
    Entity ids[OBJECTS];
    Renderer *gpu;
    Arena *arena;
    wchar_t root[260];
    unsigned terrain_mesh;
    float baked[TILE_SIDE*TILE_SIDE];
    struct Library *library;
    const struct StageDriver *driver;
    struct Generated *generated;
    const World *base;
    unsigned first,end;
    Jobs *jobs;
    const unsigned *scene_numbers;
    bool disable_reload;
} Stage;
bool stage_apply(Stage *,const Document *);
bool stage_bind(Stage *,const Object *,unsigned);
unsigned stage_mesh(Stage *,const wchar_t *,bool texture);
void stage_clear(Stage *);
bool stage_terrain(Stage *,const float *);
unsigned stage_revision(Stage *,unsigned id,bool texture);
bool stage_reload(Stage *);

void generated_close(Stage *);
