#include "convex.h"

enum { POINTS=96, FACES=2*POINTS, EDGES=3*FACES };
typedef struct { unsigned a,b,c; Vec3 normal; float distance; } Face;
typedef struct { unsigned a,b; } Edge;

static bool face(Face *out,Support *v,unsigned a,unsigned b,unsigned c,Vec3 inside) {
    Vec3 p=v[a].p;
    Vec3 n=unit3(cross3(diff(v[b].p,p),diff(v[c].p,p)));
    if(len2(n)<.5f) return false;
    float d=dot3(n,p);
    if(dot3(n,diff(inside,p))>0)
        *out=(Face){a,c,b,neg(n),-d};
    else *out=(Face){a,b,c,n,d};
    return true;
}
static void edge(Edge *edges,unsigned *count,unsigned a,unsigned b) {
    for(unsigned i=0;i<*count;i++) {
        if(edges[i].b==a && edges[i].a==b) {
            edges[i]=edges[--*count];
            return;
        }
    }
    edges[(*count)++]=(Edge){a,b};
}
static Contact witness(Face f,Support *v) {
    Support a=v[f.a],b=v[f.b],c=v[f.c];
    Vec3 ab=diff(b.p,a.p),ac=diff(c.p,a.p);
    Vec3 offset=vscale(f.normal,f.distance);
    Vec3 ap=diff(offset,a.p);
    Vec3 area=cross3(ab,ac);
    float u=dot3(cross3(ap,ac),area)/len2(area);
    float t=dot3(cross3(ab,ap),area)/len2(area);
    Vec3 p=vadd(a.a,vadd(vscale(diff(b.a,a.a),u),vscale(diff(c.a,a.a),t)));
    return (Contact){f.normal,diff(p,vscale(offset,.5f)),f.distance};
}
bool convex_contact(const Convex *a,const Convex *b,Contact *hit) {
    if(!hit || !convex_valid(a) || !convex_valid(b)) return false;
    if(a->type==SHAPE_SPHERE && b->type==SHAPE_SPHERE) {
        Vec3 delta=diff(b->center,a->center);
        float distance=sqrtf(len2(delta)),depth=a->radius+b->radius-distance;
        if(depth<=0) return false;
        Vec3 normal=distance>0?unit3(delta):(Vec3){1,0,0};
        *hit=(Contact){normal,vadd(a->center,vscale(normal,a->radius-.5f*depth)),depth};
        return true;
    }
    Support v[POINTS];
    Vec3 axis;
    if(!gjk(a,b,v,&axis)) return false;
    Vec3 inside=vscale(vadd(vadd(v[0].p,v[1].p),vadd(v[2].p,v[3].p)),.25f);
    Face faces[FACES];
    for(unsigned i=0;i<4;i++)
        if(!face(faces+i,v,i,(i+1)%4,(i+2)%4,inside)) return false;
    unsigned count=4;
    for(unsigned n=4;n<POINTS && count;n++) {
        unsigned best=0;
        for(unsigned i=1;i<count;i++) if(faces[i].distance<faces[best].distance) best=i;
        Face f=faces[best];
        v[n]=support(a,b,f.normal);
        if(dot3(f.normal,v[n].p)-f.distance<.0001f || n==POINTS-1) {
            *hit=witness(f,v);
            return hit->depth>0 && finite3(hit->point);
        }
        Edge edges[EDGES];
        unsigned boundary=0;
        for(unsigned i=count;i;i--) {
            Face h=faces[i-1];
            if(dot3(h.normal,v[n].p)<=h.distance+1e-6f) continue;
            edge(edges,&boundary,h.a,h.b);
            edge(edges,&boundary,h.b,h.c);
            edge(edges,&boundary,h.c,h.a);
            faces[i-1]=faces[--count];
        }
        for(unsigned i=0;i<boundary;i++) {
            if(count==FACES) return false;
            if(face(faces+count,v,edges[i].a,edges[i].b,n,inside)) count++;
        }
    }
    return false;
}
