#include "s3de/module.h"
#ifndef GAME_SPEED
#define GAME_SPEED 1
#endif

static void advance(void *data,float dt) {
    *(float*)data+=dt*GAME_SPEED;
}
__declspec(dllexport) const GameAPI *s3_game(void) {
    static const GameAPI api={GAME_ABI,sizeof(float),advance};
    return &api;
}
