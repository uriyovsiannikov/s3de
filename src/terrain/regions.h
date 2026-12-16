#pragma once
#include "s3de/regions.h"
#include "s3de/background.h"
enum { EDIT_LIMIT=256 };
typedef struct { unsigned seed,count; LandEdit edits[EDIT_LIMIT]; } Land;
struct Regions {
    Land land;
    bool dirty;
    Background worker;
};
