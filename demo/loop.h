#pragma once
#include <windows.h>
#include "scene.h"

int run_demo(HWND win,int show,Physics *physics,World *w,Renderer *r,Jobs *jobs,
             const unsigned ids[LAMPS],Camera cam,unsigned width,unsigned height);
