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
