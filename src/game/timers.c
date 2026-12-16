#include "s3de/states.h"
#include <math.h>

unsigned timer_start(Timers *t,double delay,double period,GameEvent e) {
    if(!isfinite(delay) || !isfinite(period) || delay<0 || period<0) return 0;
    for(unsigned i=0;i<64;i++) if(!t->slots[i].id) {
        if(!++t->sequence) ++t->sequence;
        t->slots[i]=(GameTimer){e,delay,period,t->sequence};
        return t->sequence;
    }
    return 0;
}
bool timer_cancel(Timers *t,unsigned id) {
    for(unsigned i=0;id && i<64;i++) if(t->slots[i].id==id) {
        t->slots[i].id=0;
        return true;
    }
    return false;
}
void timers_tick(Timers *t,double dt,Events *bus) {
    if(!isfinite(dt) || dt<0) return;
    for(unsigned i=0;i<64;i++) {
        GameTimer *v=t->slots+i;
        if(!v->id) continue;
        v->left-=dt;
        if(v->left>0 || !event_send(bus,v->event)) continue;
        if(v->period) v->left=v->period-fmod(-v->left,v->period);
        else v->id=0;
    }
}
