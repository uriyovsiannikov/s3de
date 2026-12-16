#pragma once
#include "s3de.h"
enum { LAMPS=24 };
void scene(World *,unsigned ids[LAMPS]);
void animate(World *,const unsigned ids[LAMPS],float t);
