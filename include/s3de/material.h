#pragma once
#include "mesh.h"
#include <stdint.h>
#include <stddef.h>

enum { TEX_SIZE=64, MAX_TEXTURES=32 };
typedef struct { unsigned texture; float repeat,emission; } Material;
// Row-major RGBA8. Slot 0 is white. Failure returns MAX_TEXTURES.
unsigned texture_upload(Renderer *,const uint32_t rgba[TEX_SIZE*TEX_SIZE]);
unsigned texture_load(Renderer *,const wchar_t *path);
