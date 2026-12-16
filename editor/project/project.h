#pragma once
#include "../core/editor.h"
bool project_load(Editor *,const wchar_t *);
bool project_save(Editor *,const wchar_t *);
void project_command(Editor *,int);
void autosave(Editor *);
bool export_game(Editor *,wchar_t *);
bool choose_file(Editor *,wchar_t *,bool,const wchar_t *,const wchar_t *);
bool confirm_discard(Editor *);
void import_file(Editor *,const wchar_t *);
void attach_asset(Editor *,int);
void asset_command(Editor *,int);
void script_open(Editor *,const wchar_t *);
void script_save(Editor *);
bool bake_shaders(const wchar_t *);
bool load_map(Editor *,const wchar_t *,unsigned);
void maps_menu(Editor *,int,int);
bool make_startup(Editor *);
bool add_map(Editor *,const wchar_t *,bool);
bool runtime_assets(Editor *,unsigned,const wchar_t *,bool debug);
bool sound_dependencies(const wchar_t *,const wchar_t *,const wchar_t *);
bool profile_copy(Editor *,const wchar_t *,const wchar_t *);
