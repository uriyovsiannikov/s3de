#pragma once
#include "s3de/stage.h"
#include "../alpine/life.h"
#include "../harbor/harbor.h"
#include "../scene.h"
#include "../flight.h"
#include "../player.h"

typedef struct Generated {
    unsigned kind,first,end;
    Arena arena;
    World *base;
    Camera camera;
    Valley valley;
    Life life;
    Harbor harbor;
    Player player;
    unsigned lamps[LAMPS];
    bool tour,audio;
    float time;
    bool meshes[MAX_MESHES],textures[MAX_TEXTURES];
} Generated;
bool generated_reset(Stage *,const Document *);
bool generated_capture(Stage *,unsigned,Document *);
void generated_key(Stage *,unsigned);
void generated_close(Stage *);
