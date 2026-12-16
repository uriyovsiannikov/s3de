struct Lamp { float4 posRadius; float4 rgb; };
struct Instance { float3 x,y,z,origin; float4 rgb; uint layer; float repeatUV,emission,pad;
    float metallic,roughness; uint normalMap; float normalScale;
};
struct Projection { float3 center; float opacity; float3 extent; float bend; float3 tint; uint layer; };
cbuffer Frame : register(b0) {
    float2 resolution;
    float aspect;
    uint lightCount;
    Lamp lights[64];
    row_major float4x4 view;
    float exposure,bloomStrength,aoStrength,shadowSoftness;
    uint debugMode,gpuVisibility; uint projectionCount,sequence;
    float3 camera; float outdoors;
    float3 sun; float clockTime;
    float fogDensity,clouds,rain,waterLevel;
    uint waterEnabled,taaEnabled,autoExposure,reflections;
    Projection projections[8];
    row_major float4x4 previousView;
    float4 jitter;
    float contactDistance,scattering,waveHeight,wind;
    float focus,blurPixels,shutterFraction,moonPhase;
};
StructuredBuffer<Instance> objects : register(t0);
Texture2D<float> depthTex : register(t1);
RWTexture2D<uint2> outputMask : register(u0);
Texture2D<uint2> tileMask : register(t2);

struct Vertex {
    float4 clip : SV_Position;
    float3 pos : POSITION;
    float3 normal : NORMAL;
    float3 color : COLOR;
    float4 material : TEXCOORD0;
    nointerpolation float4 surface : TEXCOORD3;
    nointerpolation float orm:TEXCOORD4;
    nointerpolation uint foliage : TEXCOORD5;
    float3 shadow : TEXCOORD1;
    float3 worldNormal : TEXCOORD2;
};
#include "shadow.hlsli"
#include "geometry.hlsli"
#include "tiles.hlsli"
#include "hiz.hlsli"
#include "post.hlsli"
#include "occlusion.hlsli"
#include "sky.hlsli"
#include "lighting.hlsli"
#include "cull.hlsli"
#include "lines.hlsli"
#include "sparks.hlsli"
#include "population.hlsli"
#include "waves.hlsli"
#include "outdoor.hlsli"
#include "temporal.hlsli"
#include "skin.hlsli"
#include "diffusion.hlsli"
