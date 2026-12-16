#pragma once
#include "material.h"

// Capture uploads made synchronously on the render thread during scene creation.
// Close the scope before streaming unrelated assets. Release before reusing its slots.
typedef struct {
    bool meshes[MAX_MESHES],textures[MAX_TEXTURES];
} UploadScope;
void uploads_begin(Renderer *,UploadScope *);
void uploads_end(Renderer *,UploadScope *);
void uploads_release(Renderer *,UploadScope *);
void renderer_clear_particles(Renderer *);
