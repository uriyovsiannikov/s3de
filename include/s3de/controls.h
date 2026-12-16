#pragma once
#include "arena.h"

typedef struct { unsigned short key,button; } Binding;
typedef struct {
    Binding bindings[32];
    unsigned held,pressed,released;
    float move_x,move_y,look_x,look_y;
} Controls;
bool input_bind(Controls *,unsigned action,unsigned key,unsigned button);
void input_sample(Controls *,const unsigned char keys[256],unsigned buttons);
void input_poll(Controls *,unsigned pad);
