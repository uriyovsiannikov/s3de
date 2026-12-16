#pragma once
#include "renderer.h"

typedef struct UI UI;
typedef struct { float x,y,w,h; } Rect;
typedef void (*Overlay)(UI *,void *context,float width,float height);
void ui_overlay(Renderer *,Overlay,void *context,unsigned dpi);
void ui_fill(UI *,Rect,unsigned argb);
void ui_text(UI *,Rect,const wchar_t *,unsigned argb,bool heading);
void ui_line(UI *,float x,float y,float end_x,float end_y,unsigned argb,float width);
void ui_circle(UI *,float x,float y,float radius,unsigned argb,float width);
