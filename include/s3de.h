#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct { unsigned char *data; size_t used, capacity; } Arena;
bool arena_init(Arena *, size_t bytes);
void *arena_take(Arena *, size_t bytes, size_t alignment);
void arena_free(Arena *);
#define TAKE(a,T,n) ((T*)arena_take(a,sizeof(T)*(size_t)(n),_Alignof(T)))

typedef struct Jobs Jobs;
typedef void (*Task)(void *context, unsigned index);
Jobs *jobs_create(Arena *, unsigned workers);
void jobs_run(Jobs *, Task, void *context, unsigned count);
void jobs_stop(Jobs *);

#include "s3de/material.h"
#include "s3de/profile.h"

enum { CAPACITY=4096, MAX_LIGHTS=64, POSITION=1, BOX=2, LIGHT=4 };
#include "s3de/camera.h"
typedef struct { Vec3 color; float radius; } Light;
typedef struct { Vec3 size; float yaw; Vec3 color; } Box;
typedef struct { unsigned id, generation; } Entity;
typedef struct {
    unsigned next[CAPACITY], generation[CAPACITY], mask[CAPACITY], head;
    Vec3 position[CAPACITY];
    Box box[CAPACITY];
    unsigned mesh[CAPACITY];
    Material material[CAPACITY];
    Light light[CAPACITY];
} World;
World *world_create(Arena *);
Entity spawn(World *, Vec3);
bool alive(const World *, Entity);
void despawn(World *, Entity);


Renderer *renderer_create(Arena *, void *hwnd, unsigned width, unsigned height);
bool renderer_resize(Renderer *, unsigned width, unsigned height);
bool render_camera(Renderer *, World *, Jobs *, Camera);
bool render(Renderer *, World *, Jobs *, Vec3 camera);
bool renderer_probe(Renderer *, unsigned *center_rgba);
void renderer_destroy(Renderer *);
