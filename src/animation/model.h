#pragma once
#include "s3de/transform.h"
#include "../assets/decode.h"

enum { TRANSLATION, ROTATION, SCALE };
enum { LINEAR_KEYS, STEP_KEYS, CUBIC_KEYS };
typedef struct {
    unsigned node,path,mode,count;
    float *times;
    Quat *values;
} Track;
typedef struct { Track *tracks; unsigned count; float duration; } Clip;
typedef struct { unsigned joint[4]; float weight[4]; } Influence;
typedef struct {
    Transform rest,local;
    Affine world,matrix;
    bool fixed;
    unsigned parent;
} Node;
typedef struct { unsigned node; Affine bind,pose; } Joint;
struct AnimatedModel {
    Node *nodes;
    unsigned *order,node_count;
    Joint *joints;
    unsigned joint_count;
    Clip *clips;
    unsigned clip_count;
    MeshData mesh;
    Influence *influences;
    MeshVertex *output;
};
Quat sample_track(const Track *,float time);

bool pose_world(struct AnimatedModel *);
Transform pose_mix(Transform,Transform,float);
