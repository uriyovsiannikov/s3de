#pragma once
#include "s3de/runtime.h"
#include "ids.h"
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
extern const StageDriver sample_driver;
bool generate(Stage *,unsigned);
bool sample_frame(Stage *,Simulation *,Camera,float,bool,bool);
Camera *sample_camera(Stage *);
bool generated_reset(Stage *,const Document *);
bool generated_capture(Stage *,unsigned,Document *);
void sample_key(Stage *,unsigned);
void sample_close(Stage *);
bool sample_project(Stage *,Document *,const wchar_t *,const wchar_t *);
