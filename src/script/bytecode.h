#pragma once
#include "s3de/script.h"
enum Op { SET, ADD, MUL, JUMP, POSITIVE, WAIT, AWAIT, EMIT, END, KEY, SCENE, CONTROL, SOUND };
enum { CODE_SIZE=512, FIELD_X=8, FIELD_Y, FIELD_Z, FIELD_VX, FIELD_VY, FIELD_VZ,
       FIELD_EMISSION, FIELD_CAM_X, FIELD_CAM_Y, FIELD_CAM_Z, FIELD_YAW, FIELD_PITCH, FIELD_DT, IMMEDIATE=255 };
typedef struct {
    uint8_t op,dest,src,pad;
    unsigned line,target;
    float value;
} Instruction;
bool sound_name(const wchar_t *);
struct Script {
    Instruction code[CODE_SIZE];
    unsigned count,revision;
    unsigned clips;
    wchar_t sounds[32][32];
    uint64_t digest;
};
