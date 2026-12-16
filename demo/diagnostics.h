#pragma once
#include "s3de.h"
#include <windows.h>
typedef struct { bool bounds,tree,timing; DebugView view; } Diagnostics;
void diagnostic_key(Diagnostics *,Renderer *,WPARAM);
void diagnostic_draw(Diagnostics *,Renderer *,Physics *,HWND);
