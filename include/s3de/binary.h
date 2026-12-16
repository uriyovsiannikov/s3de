#pragma once
#include "material.h"

bool pack_mesh(Arena *scratch,const wchar_t *obj,const wchar_t *output);
bool pack_texture(const wchar_t *source,const wchar_t *output);
unsigned mesh_load_binary(Renderer *,const wchar_t *path);
unsigned texture_load_binary(Renderer *,const wchar_t *path);
