#include "s3de/states.h"

bool state_push(States *s,GameState next) {
    if(s->depth==16 || s->transitioning) return false;
    s->transitioning=true;
    s->stack[s->depth++]=next;
    if(next.enter) next.enter(next.context);
    s->transitioning=false;
    return true;
}
bool state_pop(States *s) {
    if(!s->depth || s->transitioning) return false;
    s->transitioning=true;
    GameState old=s->stack[--s->depth];
    if(old.leave) old.leave(old.context);
    s->transitioning=false;
    return true;
}
void state_tick(States *s,float dt) {
    if(s->depth && !s->transitioning) {
        GameState top=s->stack[s->depth-1];
        if(top.tick) top.tick(top.context,dt);
    }
}
