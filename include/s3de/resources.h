#pragma once
#include "mesh.h"

typedef struct Resources Resources;
typedef struct { unsigned id,generation; } Resource;
typedef enum { ASSET_MESH, ASSET_TEXTURE } AssetType;
typedef enum { ASSET_INVALID, ASSET_LOADING, ASSET_READY, ASSET_FAILED } AssetState;
#define NO_RESOURCE ((Resource){UINT32_MAX,0})

Resource resource_acquire(Resources *,AssetType,const wchar_t *path,const wchar_t *member);
bool resource_retain(Resources *,Resource);
void resource_release(Resources *,Resource);
AssetState resource_state(Resources *,Resource);
unsigned resource_slot(Resources *,Resource);
unsigned resource_revision(Resources *,Resource);

Resources *resources_create(Renderer *,unsigned capacity,size_t scratch_bytes);
unsigned resources_destroy(Resources *);

bool resources_pump(Resources *,bool check_changes);
bool resource_refresh(Resources *,Resource,unsigned timeout_ms);
bool resources_wait(Resources *,Resource,unsigned timeout_ms);
// A zero budget restores immediate release. Referenced resources stay pinned.
bool resources_budget(Resources *,size_t bytes);
size_t resources_resident(const Resources *);

typedef struct { size_t budget,usage; } VideoMemory;
bool renderer_video_memory(Renderer *,VideoMemory *);
// Enable a dynamically sized cache. Manual resources_budget disables it.
bool resources_auto_budget(Resources *,size_t ceiling);
size_t resources_limit(const Resources *);
