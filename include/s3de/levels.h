#pragma once
#include "scene.h"

typedef struct {
    unsigned mask,parent; // parent is a previous node index or UINT32_MAX
    Transform local;
    Box box;
    Material material;
    Surface surface;
    unsigned mesh;
    Light light;
    Body body;
} PrefabNode;
bool instantiate(World *,const PrefabNode *,unsigned count,Vec3 origin,Entity *out);

typedef bool (*SceneFactory)(World *,Camera *,void *);
typedef struct { SceneFactory build; void *context; } SceneSlot;
typedef struct { SceneSlot slots[16]; unsigned active; } Scenes;
bool scene_switch(Scenes *,unsigned slot,World *,Camera *);
