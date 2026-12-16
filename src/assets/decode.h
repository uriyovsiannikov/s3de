#pragma once
#include "s3de/material.h"

typedef struct {
    const MeshVertex *vertices;
    const unsigned *indices;
    unsigned nv,ni;
} MeshData;
bool decode_obj(Arena *temp,const wchar_t *path,MeshData *out);
bool decode_image(const wchar_t *path,uint32_t *pixels);

typedef struct { MeshData mesh; const uint32_t *pixels; } Decoded;
bool decode_binary(const void *blob,size_t bytes,bool mesh,Decoded *result);
bool decode_gltf(Arena *,const wchar_t *,unsigned mesh_index,MeshData *);
bool decode_model(Arena *,const wchar_t *,MeshData *);
