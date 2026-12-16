#pragma once
#include "s3de/scene.h"
#include "../io/container.h"

typedef struct {
    uint32_t id,parent,mask,mesh;
    Transform transform;
    Box box;
    Material material;
    Light light;
} Record;
_Static_assert(sizeof(Record)==112 && sizeof(Camera)==20,"Scene v1 layout");

enum { WITH_BODIES=1, WITH_SURFACES=2, WITH_WIDE=4 };
_Static_assert(sizeof(Surface)==16,"Scene surface extension");
_Static_assert(sizeof(Body)==32,"Scene physics extension");

static inline bool valid_camera(Camera c) {
    return finite3(c.position) && isfinite(c.yaw) && isfinite(c.pitch);
}
static inline bool valid_record(const Record *v) {
    if(v->id>=ECS_LIMIT || (v->parent>=ECS_LIMIT && v->parent!=UINT32_MAX) || !(v->mask&POSITION) ||
       (v->mask&~(POSITION|BOX|LIGHT|COLLIDER))) return false;
    if(v->mask&BOX) {
        Vec3 s=v->box.size;
        if(!finite3(s) || s.x<=0 || s.y<=0 || s.z<=0 || !isfinite(v->box.yaw) ||
           !finite3(v->box.color) || v->mesh>=MAX_MESHES || v->material.texture>=MAX_TEXTURES ||
           !isfinite(v->material.repeat) || !isfinite(v->material.emission)) return false;
    }
    if(v->mask&LIGHT)
        return finite3(v->light.color) && isfinite(v->light.radius) && v->light.radius>=0;
    return true;
}
