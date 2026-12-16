#pragma once
#include "s3de/catalog.h"
#include "../io/container.h"
#include <wchar.h>
#include <string.h>

enum { S3_CATALOG=8 };
typedef struct { unsigned node,dependency; } Dependency;
struct AssetCatalog {
    AssetRecord *records;
    Dependency *edges;
    unsigned count,capacity,links,edge_capacity;
};
