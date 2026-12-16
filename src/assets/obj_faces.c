#include "obj.h"
#include <string.h>

static unsigned intern(Obj *o,MeshVertex v) {
    _Static_assert(sizeof(v)==32,"Packed vertex required");
    const unsigned char *bytes=(const unsigned char*)&v;
    unsigned hash=2166136261u;
    for(size_t i=0;i<sizeof(v);i++) hash=(hash^bytes[i])*16777619u;
    unsigned slot=(hash^(hash>>16))&o->mask;
    while(o->slots[slot]) {
        unsigned id=o->slots[slot]-1;
        if(!memcmp(&o->vertices[id],&v,sizeof(v))) return id;
        slot=(slot+1)&o->mask;
    }
    o->vertices[o->nv]=v;
    o->slots[slot]=o->nv+1;
    return o->nv++;
}
static bool triangle(Obj *o,Corner a,Corner b,Corner c) {
    Vec3 *p=o->attr.p;
    Vec3 origin=vscale(p[a.p],-1);
    Vec3 n=cross3(vadd(p[b.p],origin),vadd(p[c.p],origin));
    float length2=dot3(n,n);
    if(!(length2>0) || !isfinite(length2)) return false;
    n=unit3(n);
    Corner corners[]={a,b,c};
    for(unsigned i=0;i<3;i++) {
        Corner k=corners[i];
        Vec3 uv=o->attr.t[k.t];
        MeshVertex v={p[k.p],k.n?o->attr.n[k.n]:n,uv.x,uv.y};
        o->indices[o->ni++]=intern(o,v);
    }
    return true;
}
bool read_face(Obj *o,const char *s) {
    Corner first,prev,next;
    Corner count=o->attr.count;
    if(!read_corner(&s,count,&first) || !read_corner(&s,count,&prev)) return false;
    do {
        if(!read_corner(&s,count,&next)) return false;
        // Reverse winding after reflecting Z into the engine coordinate system.
        if(!triangle(o,first,next,prev)) return false;
        prev=next;
    } while(*s && *s!='#');
    return true;
}
