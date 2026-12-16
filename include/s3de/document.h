#pragma once
#include "scene.h"
#include <stddef.h>

enum { OBJECTS=16384, NO_ID=OBJECTS, STEPS=12, TILE_SIDE=17 };
// Zero selects a plain scene. Other IDs are resolved by the application stage driver.
enum { CUSTOM=0 };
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
Object object_default(const wchar_t *,Vec3);
bool document_capture(Document *,const World *,Camera,unsigned kind,unsigned first,unsigned end);
bool document_valid(const Document *);
bool stage_read(const wchar_t *,Document *);
bool stage_write(const wchar_t *,const Document *);
bool file_join(wchar_t *,const wchar_t *,const wchar_t *);
bool file_root(wchar_t *,const wchar_t *);
static inline unsigned document_bytes(const Document *d) {
    unsigned n=OBJECTS;
    while(n && !d->items[n-1].mask) n--;
    return (unsigned)(offsetof(Document,items)+n*sizeof(Object));
}
