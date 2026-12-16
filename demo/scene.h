#pragma once
#include "s3de.h"
enum { LAMPS=24 };
bool demo_assets(Renderer *,World *,const unsigned ids[LAMPS],unsigned floor_id);
bool hall(World *);
bool scene(Renderer *,World *,unsigned ids[LAMPS]);
void animate(World *,const unsigned ids[LAMPS],float t);
bool demo_surfaces(Renderer *,World *,unsigned floor_id);
void demo_unload(void);
void demo_refresh(Renderer *);
