#pragma once
#include "vector.h"

typedef struct Renderer Renderer;
typedef struct { Vec3 position,normal; float u,v; } MeshVertex;
enum { MAX_MESHES=64 };
// Zero selects the built-in box. Failure returns MAX_MESHES.
unsigned mesh_upload(Renderer *,const MeshVertex *,unsigned vertex_count,
                     const unsigned *indices,unsigned index_count);
