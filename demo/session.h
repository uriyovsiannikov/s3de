#pragma once
#include "scene.h"

typedef struct {
    GameModule module;
    States states;
    Timers timers;
    Events events;
    float time;
} Session;

void session_start(Session *);
void session_pause(Session *,bool paused);
void session_tick(Session *,float dt);
