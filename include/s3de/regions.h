#pragma once
#include "terrain.h"
typedef struct Regions Regions;
typedef struct { double x,y,z; } GlobalPoint;
typedef struct { float height,river,road,moisture; } LandSample;
typedef struct { double x,z; float radius,delta; } LandEdit;
Regions *regions_create(Arena *,unsigned seed);
LandSample regions_sample(const Regions *,double x,double z);
bool regions_edit(Regions *,LandEdit);
bool regions_save(const Regions *,const wchar_t *);
bool regions_load(Regions *,const wchar_t *);
