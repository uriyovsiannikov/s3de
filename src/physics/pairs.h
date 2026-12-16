#pragma once
#include "rigid.h"
#include "s3de/simd.h"

typedef void (*PairFn)(RigidBody *,RigidBody *,void *);
void rigid_pairs(RigidScene *,float dt,PairFn,void *);
