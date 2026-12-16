#pragma once
#include "jobs.h"
#include "world.h"
#include "camera.h"
#include "profile.h"

Renderer *renderer_create(Arena *, void *hwnd, unsigned width, unsigned height);
bool renderer_resize(Renderer *, unsigned width, unsigned height);
bool render_camera(Renderer *, World *, Jobs *, Camera);
bool render(Renderer *, World *, Jobs *, Vec3 camera);
bool renderer_probe(Renderer *, unsigned *center_rgba);
void renderer_destroy(Renderer *);

typedef struct { float exposure,bloom,occlusion,shadow_softness; } RenderSettings;
RenderSettings render_defaults(void);
bool renderer_settings(Renderer *,RenderSettings);
bool renderer_reload_shaders(Renderer *);
bool mesh_lod(Renderer *,unsigned source,unsigned simplified,float below_pixels);
void renderer_gpu_culling(Renderer *,bool enabled);
Renderer *renderer_offscreen(Arena *,unsigned width,unsigned height,bool hardware);

typedef struct {
    Vec3 sun;
    float time,fog,clouds,rain,water_level;
    bool water,taa,auto_exposure,reflections;
    float contact_distance,scattering,wave_height,wind;
} Environment;
bool renderer_environment(Renderer *,const Environment *);

typedef struct {
    Vec3 center; float opacity;
    Vec3 half; float refraction;
    Vec3 tint; unsigned texture;
} Projection;
// Refraction > 0 selects a transparent box. Otherwise project a decal along Y.
bool renderer_projections(Renderer *,const Projection *,unsigned count);

typedef struct { float minimum,maximum,target_ms; } ResolutionPolicy;
// Requires outdoor temporal resolve. Pass NULL for native resolution.
bool renderer_resolution(Renderer *,const ResolutionPolicy *);
float renderer_scale(const Renderer *);

typedef struct { float focus,blur_pixels,shutter_fraction,moon_phase; } Lens;
bool renderer_lens(Renderer *,Lens);
float photographic_exposure(float f_number,float shutter_seconds,float iso,float compensation_ev);
