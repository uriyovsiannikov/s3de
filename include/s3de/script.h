#pragma once
#include "world.h"
#include "events.h"
#include "camera.h"
typedef struct {
    Camera camera;
    void *context;
    bool (*sound)(void *,const wchar_t *);
    unsigned controller; // 0 scripted, 1 free flight, 2 walking
    bool keys[256];
    unsigned next_scene; // 1-based project index, zero when idle
} ScriptHost;
typedef struct Script Script;
typedef struct Fiber Fiber;
typedef enum { VM_RUNNING, VM_WAITING, VM_PAUSED, VM_DONE, VM_ERROR } ScriptStatus;
typedef struct { ScriptStatus status; unsigned line; float registers[8]; } ScriptDebug;
Script *script_create(Arena *);
bool script_compile(Script *,const char *source,unsigned *error_line);
bool script_sounds(const wchar_t *path,bool (*visit)(void *,const wchar_t *),void *context);
bool script_check_scenes(const wchar_t *,const unsigned *excluded,unsigned count,unsigned *line);
bool script_cook(const wchar_t *source,const wchar_t *output,unsigned *error);
bool script_load(Script *,const wchar_t *path);
bool script_refresh(Script *,const wchar_t *path,unsigned *error_line);
Fiber *script_start(Arena *,Script *,World *,Entity,Events *output);
void script_host(Fiber *,ScriptHost *);
ScriptStatus script_tick(Fiber *,float dt,unsigned budget);
bool script_event(Fiber *,GameEvent);
void script_break(Fiber *,unsigned line);
ScriptDebug script_inspect(const Fiber *);
ScriptStatus script_resume(Fiber *,bool single_step);
