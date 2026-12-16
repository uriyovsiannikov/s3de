#pragma once
#include "animation.h"

// A leaf samples a clip. A branch blends earlier entries a and b by weight.
typedef struct {
    bool branch;
    unsigned clip,a,b;
    float weight;
} BlendNode;
typedef struct { const BlendNode *nodes; unsigned count; } BlendTree;
// Phase is measured in cycles. Use UINT32_MAX to keep root translation in the pose.
bool animation_blend(AnimatedModel *,BlendTree,float phase,unsigned root,Vec3 *motion);

typedef struct { float phase; unsigned id; } MotionEvent;
typedef struct {
    BlendTree tree;
    float seconds;
    const MotionEvent *events; // Sorted by phase in (0,1].
    unsigned count;
} MotionState;
typedef struct MotionPlayer MotionPlayer;
typedef void (*MotionCallback)(void *,unsigned event);
// Model, states, blend trees and event lists are borrowed by the player.
MotionPlayer *motion_create(Arena *,AnimatedModel *,const MotionState *,unsigned count,unsigned root);
bool motion_transition(MotionPlayer *,unsigned state,float fade_seconds);
bool motion_step(MotionPlayer *,float dt,Vec3 *delta,MotionCallback,void *context);
