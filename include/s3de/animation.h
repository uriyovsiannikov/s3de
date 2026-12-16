#pragma once
#include "mesh.h"
#include "transform.h"

// One mutable pose per model. The caller retains the arena for its lifetime.
typedef struct AnimatedModel AnimatedModel;
AnimatedModel *animation_load(Arena *,const wchar_t *path,unsigned mesh_node);
unsigned animation_count(const AnimatedModel *);
float animation_duration(const AnimatedModel *,unsigned clip);
bool animation_sample(AnimatedModel *,unsigned clip,float seconds,bool loop);
const MeshVertex *animation_vertices(const AnimatedModel *,unsigned *count);
unsigned animation_upload(Renderer *,const AnimatedModel *);
bool animation_update(Renderer *,unsigned mesh,const AnimatedModel *);
AnimatedModel *animation_decode(Arena *,const void *bytes,size_t size,unsigned mesh_node);
// The source arena must outlive the new instance.
AnimatedModel *animation_instance(Arena *,const AnimatedModel *source);
bool animation_pack(Arena *scratch,const wchar_t *source,unsigned node,const wchar_t *output);
AnimatedModel *animation_unpack(Arena *,const void *,size_t);
AnimatedModel *animation_open(Arena *,const wchar_t *path);

bool animation_pose(AnimatedModel *,unsigned clip,float seconds,bool loop);
bool animation_skin(AnimatedModel *);
bool animation_socket(const AnimatedModel *,unsigned node,Transform offset,Affine *out);

// Keep the source model alive for the lifetime of the GPU mesh.
bool animation_gpu(Renderer *,unsigned mesh,const AnimatedModel *);

// Target is in model space. Returns true when the tip reaches tolerance.
bool animation_ik(AnimatedModel *,unsigned tip,unsigned chain,Vec3 target,unsigned iterations,float tolerance);
typedef struct { const Vec3 *positions,*normals; unsigned count; float weight; } MorphTarget;
// Deltas are in bind space. Produces CPU vertices for animation_update.
bool animation_morph(AnimatedModel *,const MorphTarget *,unsigned count);
