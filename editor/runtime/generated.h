#pragma once
#include "document.h"
#include "../../demo/alpine/life.h"
#include "../../demo/harbor/harbor.h"
#include "../../demo/scene.h"
#include "../../demo/flight.h"
#include "../../demo/player.h"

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
bool generated_frame(Stage *,Camera *,float,bool,bool);
void generated_key(Stage *,unsigned);
void generated_close(Stage *);
