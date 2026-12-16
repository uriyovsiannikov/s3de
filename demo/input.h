#pragma once
#include <windows.h>
#include <stdbool.h>
#include "s3de/camera.h"

bool input_init(HWND window);
void input_event(HWND window,UINT message,LPARAM data);
void fly(Camera *camera,float dt);
