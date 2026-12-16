#pragma once
#include "s3de/population.h"
#include "../io/container.h"
enum { GEO_TYPE=10,GEO_LEVELS=10,GEO_WIDTH=96,GEO_LIMIT=3000000 };
typedef struct { unsigned vertices,hash; float error; } GeoPage;
typedef struct { GeoPage pages[GEO_LEVELS]; Vec3 center; unsigned hash; } GeoDirectory;
static inline unsigned geo_hash(const void *p,unsigned n) {
    return hash_block(2166136261u,(Block){p,n});
}
