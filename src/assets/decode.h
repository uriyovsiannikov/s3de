#pragma once
#include "s3de/material.h"

typedef struct {
    const MeshVertex *vertices;
    const unsigned *indices;
    unsigned nv,ni;
} MeshData;
bool decode_obj(Arena *temp,const wchar_t *path,MeshData *out);
bool decode_image(const wchar_t *path,uint32_t *pixels);
