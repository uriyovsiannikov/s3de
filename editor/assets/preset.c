#include "assets.h"

enum { SURFACE_VERSION=0x53334D01 };
typedef struct {
    Vec3 color;
    Surface surface;
    MaterialDetail detail;
    float repeat,emission;
    wchar_t texture[80];
} Preset;

bool preset_save(const wchar_t *path,const Object *o) {
    Preset p={.color=o->box.color,.surface=o->surface,.detail=o->detail,
        .repeat=o->material.repeat,.emission=o->material.emission};
    wcscpy(p.texture,o->texture);
    return save_write(path,SURFACE_VERSION,&p,sizeof(p));
}
bool preset_load(const wchar_t *path,Object *o) {
    const wchar_t *ext=wcsrchr(path,L'.');
    if(ext && !_wcsicmp(ext,L".s3mat")) return material_load(path,&o->detail);
    Preset p;
    if(!save_read(path,SURFACE_VERSION,&p,sizeof(p)) || !finite3(p.color) ||
       !valid_surface(p.surface) || !isfinite(p.repeat+p.emission) || p.texture[79] ||
       wcspbrk(p.texture,L"/\\:")) return false;
    o->box.color=p.color;
    o->surface=p.surface;
    o->detail=p.detail;
    o->material=(Material){0,p.repeat,p.emission};
    wcscpy(o->texture,p.texture);
    return true;
}
