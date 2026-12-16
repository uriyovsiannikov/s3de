#pragma once
#include "access.h"
#include "../animation/model.h"
#include <string.h>

typedef struct AnimatedModel AnimatedModel;
static inline unsigned length_of(Json *a) {
    unsigned n=0;
    for(Json *j=first(a);j && j<a->next;j=j->next) n++;
    return n;
}
static inline bool matrix_from_gltf(const float m[16],Affine *out) {
    for(unsigned i=0;i<16;i++) if(!isfinite(m[i])) return false;
    if(m[3] || m[7] || m[11] || m[15]!=1) return false;
    *out=(Affine){{m[0],m[1],-m[2]},{m[4],m[5],-m[6]},
                  {-m[8],-m[9],m[10]},{m[12],m[13],-m[14]}};
    return true;
}
bool import_nodes(Arena *,Document *,AnimatedModel *);
bool import_clips(Arena *,Document *,AnimatedModel *);
bool import_skin(Arena *,Document *,AnimatedModel *,Json *);
