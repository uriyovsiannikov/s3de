#pragma once
#include "model.h"
#include "s3de/animation.h"
#include "../io/container.h"
#include <string.h>
enum { S3_RIG=7, RIG_VERSION=1 };
typedef struct { unsigned nv,ni,nodes,joints,clips; } Counts;
typedef struct { Transform rest; Affine matrix; unsigned parent,fixed; } BoneRecord;
typedef struct { unsigned node; Affine bind; } BindRecord;
typedef struct { unsigned node,path,mode,count; } KeyRecord;
_Static_assert(sizeof(BoneRecord)==96 && sizeof(BindRecord)==52 && sizeof(MeshVertex)==32,"rig format");
