#pragma once
#include "editor.h"
bool open_window(Editor *,HINSTANCE);
bool message_loop(Editor *);
void shortcut(Editor *,WPARAM);
void mouse(Editor *,HWND,UINT,WPARAM,LPARAM);
