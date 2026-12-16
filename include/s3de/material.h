#pragma once
#include "mesh.h"
#include <stdint.h>
#include <stddef.h>

enum { TEX_SIZE=64, MAX_TEXTURES=2048 };
typedef struct { unsigned texture; float repeat,emission; } Material;
typedef struct {
    float metallic,roughness;
    unsigned normal_map;
    float normal_scale;
} Surface;

static inline Surface default_surface(void) {
    return (Surface){0,.65f,0,1};
}
static inline bool valid_surface(Surface s) {
    return s.metallic>=0 && s.metallic<=1 && s.roughness>=0 && s.roughness<=1 &&
           s.normal_map<MAX_TEXTURES && isfinite(s.normal_scale) && s.normal_scale>=0;
}
// Row-major RGBA8. Slot 0 is white. Failure returns MAX_TEXTURES.
unsigned texture_upload(Renderer *,const uint32_t rgba[TEX_SIZE*TEX_SIZE]);
unsigned texture_load(Renderer *,const wchar_t *path);
// ORM channels: red occlusion, green roughness, blue metallic. Zero unbinds.
bool texture_orm(Renderer *,unsigned albedo,unsigned orm);

// HD slices are one-based. Base alpha stores height. Zero keeps the legacy atlas.
typedef struct {
    unsigned base,normal,orm,rock;
    float height,world_scale,coat,coat_roughness;
    float anisotropy,subsurface,slope,blend;
} MaterialDetail;
bool material_save(const wchar_t *,MaterialDetail);
bool material_load(const wchar_t *,MaterialDetail *);
bool material_maps(Renderer *,unsigned side,unsigned layers,const uint32_t *rgba);
bool material_detail(Renderer *,unsigned texture,MaterialDetail);

// Copy pixels and mip levels into another occupied layer, preserving its material parameters.
bool texture_copy(Renderer *,unsigned destination,unsigned source);
