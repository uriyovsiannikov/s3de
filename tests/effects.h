#pragma once
#include "s3de.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

static inline unsigned red_pixel(Renderer *r,World *w,Camera camera,RenderSettings settings) {
    unsigned rgba;
    assert(renderer_settings(r,settings));
    assert(render_camera(r,w,NULL,camera));
    assert(renderer_probe(r,&rgba));
    return rgba&255;
}
static inline unsigned block(World *w,Vec3 center,Vec3 size) {
    Entity e=spawn(w,center);
    assert(alive(w,e));
    w->mask[e.id]|=BOX;
    w->box[e.id].size=size;
    return e.id;
}
