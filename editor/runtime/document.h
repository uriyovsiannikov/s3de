#pragma once
#include "s3de.h"

enum { OBJECTS=16384, NO_ID=OBJECTS, STEPS=12, TILE_SIDE=17 };
enum { CUSTOM, ALPINE, HARBOR, MERIDIAN };
typedef struct {
    unsigned mask,parent;
    wchar_t name[40],model[80],texture[80],script[80];
    Transform transform;
    Box box;
    Material material;
    MaterialDetail detail;
    Surface surface;
    Body body;
    Light light;
    unsigned terrain;
    wchar_t prefab[80];
    unsigned source;
} Object;
typedef struct {
    Camera camera;
    Vec3 sun;
    float heights[TILE_SIDE*TILE_SIDE];
    unsigned generator;
    Object items[OBJECTS];
} Document;
typedef struct {
    World *world;
    Entity ids[OBJECTS];
    Renderer *gpu;
    Arena *arena;
    wchar_t root[260];
    unsigned terrain_mesh;
    float baked[TILE_SIDE*TILE_SIDE];
    struct Library *library;
    struct Generated *generated;
    Jobs *jobs;
} Stage;
Object object_default(const wchar_t *,Vec3);
bool document_valid(const Document *);
bool stage_apply(Stage *,const Document *);
bool stage_bind(Stage *,const Object *,unsigned);
bool stage_read(const wchar_t *,Document *);
bool stage_write(const wchar_t *,const Document *);
bool file_join(wchar_t *,const wchar_t *,const wchar_t *);
bool file_root(wchar_t *,const wchar_t *);
unsigned stage_mesh(Stage *,const wchar_t *,bool texture);
void stage_clear(Stage *);
bool stage_terrain(Stage *,const float *);
bool stage_reload(Stage *);
static inline unsigned document_bytes(const Document *d) {
    unsigned n=OBJECTS;
    while(n && !d->items[n-1].mask) n--;
    return (unsigned)(offsetof(Document,items)+n*sizeof(Object));
}
bool generate(Stage *,unsigned);
void generated_close(Stage *);
