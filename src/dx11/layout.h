#pragma once
#include "s3de.h"

typedef struct { Vec3 pos; float radius; Vec3 color; float pad; } Lamp;
typedef struct {
    float width,height,aspect;
    unsigned count;
    Lamp lights[MAX_LIGHTS];
    Mat4 view;
    RenderSettings settings;
    unsigned mode[4];
    Vec3 camera; float outdoors;
    Vec3 sun; float time;
    float fog,clouds,rain,water;
    unsigned options[4];
    Projection projections[8];
    Mat4 previous;
    float jitter[4];
    float contact_distance,scattering,wave_height,wind;
    Lens lens;
} Frame;
typedef struct {
    Affine model;
    Vec3 color;
    float radius;
    Material material;
    float reserved;
    Surface surface;
} Instance;
_Static_assert(sizeof(Frame)==2720 && sizeof(Instance)==96,"HLSL layout");

typedef struct {
    ID3D11ShaderResourceView *vertices;
    ID3D11Buffer *indices;
    unsigned count;
    float radius;
    size_t bytes;
    unsigned animated_vertices;
    ID3D11ShaderResourceView *skin_inputs[3];
    ID3D11UnorderedAccessView *skin_output;
    unsigned joint_count;
    float rest_radius;
    const MeshVertex *rest;
} Mesh;
