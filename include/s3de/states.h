#pragma once
#include "events.h"

typedef struct {
    void *context;
    void (*enter)(void *);
    void (*tick)(void *,float);
    void (*leave)(void *);
} GameState;
typedef struct { GameState stack[16]; unsigned depth; bool transitioning; } States;
bool state_push(States *,GameState);
bool state_pop(States *);
void state_tick(States *,float);

typedef struct { GameEvent event; double left,period; unsigned id; } GameTimer;
typedef struct { GameTimer slots[64]; unsigned sequence; } Timers;
unsigned timer_start(Timers *,double delay,double period,GameEvent);
bool timer_cancel(Timers *,unsigned id);
void timers_tick(Timers *,double dt,Events *);
