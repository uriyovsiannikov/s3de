#pragma once
#include "s3de.h"

typedef struct {
    Renderer *renderer;
    RenderSettings *settings;
    Pointer mouse;
    bool menu,console,profile,paused,walking,valley;
    unsigned preset;
    wchar_t entry[80],reply[100];
} Hud;
void hud_draw(UI *,void *,float width,float height);
