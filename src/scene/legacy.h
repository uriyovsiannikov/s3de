#pragma once
#include "s3de/document.h"
#include "s3de/saves.h"
enum { OLD_SLOTS=512, OLD_SIZE=offsetof(Object,prefab) };
typedef struct {
    Camera camera;
    Vec3 sun;
    float heights[TILE_SIDE*TILE_SIDE];
    unsigned char items[OLD_SLOTS][OLD_SIZE];
    wchar_t prefab[OLD_SLOTS][80];
} Legacy;
