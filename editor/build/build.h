#pragma once
#include "../project/project.h"
#include "s3de/launch.h"

typedef struct {
    wchar_t title[48],company[48],version[24],icon[260];
    unsigned debug,console,hot_reload;
    unsigned excluded[MAPS];
    unsigned packed,compile_scripts,compile_shaders,prune,symbols;
} Profile;
bool profile_read(Editor *,Profile *);
bool profile_save(Editor *,const Profile *);
bool profile_valid(const Profile *);
bool cook_scene(Editor *,const Profile *,Document *,const wchar_t *);
bool cook_extra(Editor *,const Profile *,const wchar_t *);
bool build_data(Editor *,const Profile *,const wchar_t *,bool *);
bool package_game(const wchar_t *,const wchar_t *);
bool build_game(Editor *,wchar_t *,wchar_t *);
bool brand_game(const wchar_t *,const Profile *);
bool build_launch(Editor *,const wchar_t *,const wchar_t *);
