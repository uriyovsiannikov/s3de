#pragma once
#include "s3de/arena.h"
#include "s3de/mesh.h"

typedef struct { unsigned p,t,n; } Corner;
typedef struct { Vec3 *p,*t,*n; Corner count; } Attributes;
typedef struct {
    Attributes attr;
    MeshVertex *vertices;
    unsigned *indices;
    unsigned nv,ni;
    unsigned *slots,mask;
} Obj;

const char *skip_space(const char *s);
bool read_attribute(const char *s,Vec3 *v,unsigned components);
bool read_corner(const char **line,Corner count,Corner *out);

bool read_face(Obj *obj,const char *s);
