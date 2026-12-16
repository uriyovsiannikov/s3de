#pragma once
#include "s3de/script.h"
enum Op { SET, ADD, MUL, JUMP, POSITIVE, WAIT, AWAIT, EMIT, END };
enum { CODE_SIZE=512, FIELD_X=8, FIELD_Y, FIELD_Z, FIELD_VX, FIELD_VY, FIELD_VZ,
       FIELD_EMISSION, FIELD_DT, IMMEDIATE=255 };
typedef struct {
    uint8_t op,dest,src,pad;
    unsigned line,target;
    float value;
} Instruction;
struct Script {
    Instruction code[CODE_SIZE];
    unsigned count,revision;
    uint64_t digest;
};
