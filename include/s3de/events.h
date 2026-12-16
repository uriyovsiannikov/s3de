#pragma once
#include "arena.h"
#include <stdatomic.h>

enum { EVENT_CAPACITY=256, EVENT_LISTENERS=32 };
typedef struct { unsigned type,key; intptr_t value; } GameEvent;
typedef void (*EventFn)(void *,GameEvent);
typedef struct { unsigned type; EventFn callback; void *context; } Listener;
typedef struct {
    atomic_uint read,write;
    GameEvent queue[EVENT_CAPACITY];
    Listener listeners[EVENT_LISTENERS];
} Events;

// One producer and one consumer per channel. Dispatch on the consumer thread.
bool event_send(Events *,GameEvent);
bool event_receive(Events *,GameEvent *);
bool event_listen(Events *,Listener);
void event_remove(Events *,void *context);
unsigned event_dispatch(Events *);
