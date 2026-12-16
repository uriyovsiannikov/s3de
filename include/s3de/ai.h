#pragma once
#include "terrain.h"
#include "physics.h"

typedef struct NavMesh NavMesh;
typedef struct { Vec3 origin; unsigned width,depth; float cell,min_y,max_slope; } NavSettings;
NavMesh *nav_build(Arena *,NavSettings,HeightFn,void *context);
bool nav_block(NavMesh *,unsigned x,unsigned z,bool blocked);
bool nav_walkable(const NavMesh *,Vec3 point);

typedef struct { Vec3 *points; unsigned capacity,count,next,revision; Vec3 goal; } NavPath;
bool nav_clear(const NavMesh *,Vec3 start,Vec3 goal);
bool nav_path(NavMesh *,Vec3 start,Vec3 goal,NavPath *);
bool nav_follow(NavMesh *,NavPath *,Vec3 position,Vec3 goal,float tolerance,Vec3 *waypoint);

typedef enum { AI_FAILURE, AI_SUCCESS, AI_RUNNING } BehaviorStatus;
typedef enum { AI_LEAF, AI_SEQUENCE, AI_SELECTOR } BehaviorKind;
typedef BehaviorStatus (*BehaviorAction)(void *context,float dt);
typedef struct Behavior {
    BehaviorKind kind;
    BehaviorAction action;
    const struct Behavior *children;
    unsigned count;
} Behavior;
BehaviorStatus behavior_tick(const Behavior *,void *context,float dt);
enum { SENSE_VISIBLE=1, SENSE_HEARD=2 };
typedef struct { Vec3 position,forward; float range,cosine,hearing; } Perception;
unsigned perceive(Perception,Vec3 target,float loudness,const Physics *);

typedef struct { Vec3 position,velocity; unsigned group; } Agent;
typedef struct { Vec3 goal; float speed,separation,cohesion,alignment; } Flock;
Vec3 agent_steer(const NavMesh *,const Agent *,unsigned count,unsigned index,Flock);
