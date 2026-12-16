#pragma once
#include "arena.h"

enum { GAME_ABI=1 };
typedef void (*GameStep)(void *state,float dt);
typedef struct { unsigned abi,state_bytes; GameStep step; } GameAPI;
typedef struct {
    void *handle;
    GameStep step;
    uint64_t stamp;
    unsigned state_bytes;
    wchar_t file[260],copy[260];
} GameModule;
// Call between frames on the owner thread. The host owns the state.
bool module_refresh(GameModule *,const wchar_t *path,unsigned state_bytes);
void module_close(GameModule *);
