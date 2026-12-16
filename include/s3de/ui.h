#pragma once
#include "renderer.h"

typedef struct UI UI;
typedef struct { float x,y,w,h; } Rect;
typedef void (*Overlay)(UI *,void *context,float width,float height);
void ui_overlay(Renderer *,Overlay,void *context,unsigned dpi);
void ui_fill(UI *,Rect,unsigned argb);
void ui_text(UI *,Rect,const wchar_t *,unsigned argb,bool heading);
