#include "s3de/events.h"

bool event_send(Events *bus,GameEvent e) {
    unsigned w=atomic_load_explicit(&bus->write,memory_order_relaxed);
    unsigned r=atomic_load_explicit(&bus->read,memory_order_acquire);
    if(w-r>=EVENT_CAPACITY) return false;
    bus->queue[w%EVENT_CAPACITY]=e;
    atomic_store_explicit(&bus->write,w+1,memory_order_release);
    return true;
}
bool event_receive(Events *bus,GameEvent *e) {
    unsigned r=atomic_load_explicit(&bus->read,memory_order_relaxed);
    if(r==atomic_load_explicit(&bus->write,memory_order_acquire)) return false;
    *e=bus->queue[r%EVENT_CAPACITY];
    atomic_store_explicit(&bus->read,r+1,memory_order_release);
    return true;
}
bool event_listen(Events *bus,Listener listener) {
    if(!listener.callback) return false;
    for(unsigned i=0;i<EVENT_LISTENERS;i++) if(!bus->listeners[i].callback) {
        bus->listeners[i]=listener;
        return true;
    }
    return false;
}
void event_remove(Events *bus,void *context) {
    for(unsigned i=0;i<EVENT_LISTENERS;i++)
        if(bus->listeners[i].context==context) bus->listeners[i]=(Listener){0};
}
unsigned event_dispatch(Events *bus) {
    unsigned count=0;
    GameEvent e;
    while(count<EVENT_CAPACITY && event_receive(bus,&e)) {
        for(unsigned i=0;i<EVENT_LISTENERS;i++) {
            Listener l=bus->listeners[i];
            if(l.callback && l.type==e.type) l.callback(l.context,e);
        }
        count++;
    }
    return count;
}
