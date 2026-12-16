#pragma once
#include "../project/project.h"
enum { MODEL_FILE=1, IMAGE_FILE, MATERIAL_FILE, SCRIPT_FILE, SCENE_FILE, PREFAB_FILE, AUDIO_FILE };
bool preview_asset(Editor *,int);
void asset_poll(Editor *);
bool thumbnail(Editor *,AssetFile *,int,int);
bool preset_save(const wchar_t *,const Object *);
bool preset_load(const wchar_t *,Object *);
void prefab(Editor *,int,const wchar_t *);
