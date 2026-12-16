#pragma once
#include "world.h"
#include "camera.h"

bool scene_save(const wchar_t *path,World *world,Camera camera);

typedef struct { unsigned meshes[MAX_MESHES], textures[MAX_TEXTURES]; } SceneBindings;
// NULL bindings retain stored resource slots. Acquire fresh handles after loading.
bool scene_load(const wchar_t *path,World *,Camera *,const SceneBindings *bindings);
