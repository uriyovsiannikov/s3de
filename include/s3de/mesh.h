#pragma once
#include "vector.h"
#include "arena.h"

typedef struct Renderer Renderer;
typedef struct { Vec3 position,normal; float u,v; } MeshVertex;
enum { MAX_MESHES=4096 };
// Zero selects the built-in box. Failure returns MAX_MESHES.
unsigned mesh_upload(Renderer *,const MeshVertex *,unsigned vertex_count,
                     const unsigned *indices,unsigned index_count);
// Scratch memory is reclaimed on both success and failure.
unsigned mesh_load_obj(Renderer *,Arena *scratch,const wchar_t *path);
unsigned mesh_load_gltf(Renderer *,Arena *,const wchar_t *path,unsigned mesh_index);
