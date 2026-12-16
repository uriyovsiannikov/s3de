#pragma once
#include <windows.h>
#include <stdbool.h>
#include "s3de/camera.h"

#include "s3de/controls.h"
enum { RIGHTWARD, LEFTWARD, FORWARD, BACKWARD, UPWARD, DOWNWARD, FAST, JUMP, WALK, PAUSE_GAME };
extern Controls controls;
bool input_init(HWND window);
void input_event(HWND window,UINT message,LPARAM data);
Vec3 control_camera(Camera *camera,float dt,bool walking);
