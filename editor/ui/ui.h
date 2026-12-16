#pragma once
#include "../core/editor.h"
enum {
    BASE=0x101217, PANEL=0x1b1e25, RAISED=0x232731, HOVER=0x303743,
    LINE=0x303540, TEXT=0xe0e5ed, DIM=0x929eaf, MUTED=0x748195,
    ACCENT=0x60b1ff, ACTIVE=0x244566, GREEN=0x64d9a1, AMBER=0xf5bd70,
    RED=0xf07f87, BLUE=0x6daaff
};
enum Icon { CUBE, BULB, FOLDER_ICON, SUN_ICON, LAND_ICON, PAGE_ICON, CROSS_ICON,
            PLAY_ICON, PAUSE_ICON, STOP_ICON, STEP_ICON, DOWN_ICON, RIGHT_ICON, LOGO_ICON };
void fonts(Editor *,bool);
void fill(Editor *,Area,unsigned);
void round_box(Editor *,Area,unsigned,int);
void stroke(Editor *,int,int,int,int,unsigned);
void polygon(Editor *,POINT *,int,unsigned);
void icon(Editor *,int,int,int,unsigned);
void label(Editor *,Area,const wchar_t *,unsigned,HFONT,int);
void text_at(Editor *,int,int,int,const wchar_t *,unsigned);
void hit(Editor *,Area,int,int);
Hit target(Editor *,int,int);
void button(Editor *,Area,const wchar_t *,int,int,bool);
void toolbar(Editor *);
void panel_draw(Editor *,int,Area);
void tree_panel(Editor *,Area);
void inspector(Editor *,Area);
void asset_panel(Editor *,Area);
void tools_panel(Editor *,int,Area);
void tabs(Editor *,int);
void set_tab(Editor *,int);
void menu(Editor *,int,int,int);
void edit_begin(Editor *,Hit);
void edit_finish(Editor *,bool);
void numeric_field(Editor *,Area,int,float,unsigned);
void update_field(Editor *,int,float);
float read_field(Editor *,int);
void scroll_panel(Editor *,int,int);
void ui_hover(Editor *,int,int);
void dock_tab(Editor *,int,int);
void wordmark(Editor *,int,int);
void show_editor(Editor *,int);
void save_placement(Editor *);
struct Canvas *canvas_create(Editor *,HWND);
void canvas_free(struct Canvas *);
bool canvas_begin(Editor *,struct Canvas *,int,int);
bool canvas_end(Editor *);
void clip_begin(Editor *,Area);
void clip_end(Editor *);
void bitmap(Editor *,int,int,const uint32_t *);
enum { SPACE=16384 };
bool detach(Editor *,int,RECT);
void reattach(Editor *,int);
void restore_windows(Editor *);
void close_windows(Editor *);
void paint_windows(Editor *);
HWND panel_owner(Editor *,int *);
void mouse_point(Editor *,HWND,UINT,POINT *);
void cover(Editor *,int,int);
void settings_draw(Editor *,int,int);
unsigned palette(Editor *,unsigned);
unsigned hover_color(Editor *,Area,unsigned);
void hover_update(Editor *);
void hint(Editor *,int,int);
unsigned shortcut_for(Editor *,int);
void transform_bar(Editor *);
