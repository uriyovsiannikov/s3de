#pragma once
#include "s3de/regions.h"
#include "s3de/background.h"
enum { EDIT_LIMIT=256 };
typedef struct { unsigned seed,count; LandEdit edits[EDIT_LIMIT]; } Land;
enum { REGION_EDGE=128, CELLS=32, DISTRICT_ROW=33, WINDOW=9, HOMES=6 };
typedef struct {
    double x,z;
    Entity ground,homes[HOMES];
    unsigned mesh;
} District;
typedef struct {
    MeshVertex vertices[DISTRICT_ROW*DISTRICT_ROW];
    Vec3 houses[HOMES];
    unsigned count;
    int reuse;
} DistrictData;
struct Regions {
    GlobalPoint origin,target;
    District live[WINDOW];
    DistrictData pending[WINDOW];
    unsigned indices[CELLS*CELLS*6];
    bool resident;
    Land land;
    bool dirty;
    Background worker;
};

void districts_generate(void *,unsigned);
