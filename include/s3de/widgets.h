#pragma once
#include "ui.h"

typedef struct { float x,y; bool clicked; unsigned focus; wchar_t pending; } Pointer;
typedef struct { UI *ui; Pointer *pointer; Rect content; } Panel;
Panel ui_panel(UI *,Pointer *,Rect);
Rect ui_row(Panel *,float height);
bool ui_button(Panel *,const wchar_t *,bool selected);
bool ui_list(Panel *,const wchar_t *const *,unsigned count,unsigned *index);
bool ui_field(Panel *,unsigned id,const wchar_t *);
bool ui_char(Pointer *,unsigned id,wchar_t *text,size_t capacity,wchar_t ch);
