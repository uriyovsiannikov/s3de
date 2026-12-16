#pragma once
#include "s3de.h"

bool flight_init(Renderer *,World *,const wchar_t *path,bool packed);
bool flight_frame(Renderer *,World *,float time);
void flight_free(void);
