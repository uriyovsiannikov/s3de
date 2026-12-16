#pragma once
#include "resources.h"

typedef struct { uint8_t bytes[16]; } AssetId;
typedef enum { COOK_MESH, COOK_TEXTURE, COOK_RIG, COOK_ARCHIVE, COOK_INPUT } AssetRecipe;
typedef struct AssetCatalog AssetCatalog;
typedef struct {
    AssetId id;
    AssetRecipe recipe;
    wchar_t source[260],output[260];
    uint64_t fingerprint,product;
} AssetRecord;

AssetCatalog *catalog_create(Arena *,unsigned capacity,unsigned edges);
AssetCatalog *catalog_open(Arena *,const wchar_t *path);
bool catalog_save(const AssetCatalog *,const wchar_t *path);
AssetId asset_uuid(void);
unsigned catalog_add(AssetCatalog *,AssetId,AssetRecipe,const wchar_t *source,const wchar_t *output);
bool catalog_depends(AssetCatalog *,unsigned asset,unsigned dependency);
const AssetRecord *catalog_find(const AssetCatalog *,AssetId);
Resource catalog_acquire(const AssetCatalog *,Resources *,AssetId,const wchar_t *archive);

// Dependencies must be registered before their consumers.
bool catalog_build(AssetCatalog *,const AssetCatalog *previous,Arena *scratch,unsigned *rebuilt);
