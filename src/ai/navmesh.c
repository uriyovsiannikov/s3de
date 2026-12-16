#include "nav.h"

static Triangle triangle(Vec3 a,Vec3 b,Vec3 c,NavSettings s,unsigned u,unsigned v,unsigned w) {
    Vec3 normal=unit3(cross3(vadd(b,vscale(a,-1)),vadd(c,vscale(a,-1))));
    bool ok=fabsf(normal.y)>=1/sqrtf(1+s.max_slope*s.max_slope) &&
        a.y>=s.min_y && b.y>=s.min_y && c.y>=s.min_y;
    return (Triangle){.center=vscale(vadd(a,vadd(b,c)),1.f/3),.adjacent={u,v,w},.slope_ok=ok};
}
NavMesh *nav_build(Arena *a,NavSettings s,HeightFn height,void *context) {
    if(!a || !height || !s.width || !s.depth || !finite3(s.origin) ||
       s.width>UINT32_MAX/2/s.depth || !(s.cell>0) || !(s.max_slope>=0) ||
       !isfinite(s.cell+s.max_slope+s.min_y)) return NULL;
    NavMesh *m=TAKE(a,NavMesh,1);
    if(!m) return NULL;
    unsigned n=2*s.width*s.depth;
    *m=(NavMesh){.config=s,.count=n,.revision=1};
    m->faces=TAKE(a,Triangle,n);
    m->heap=TAKE(a,unsigned,n);
    m->chain=TAKE(a,unsigned,n);
    if(!m->faces || !m->heap || !m->chain) return NULL;
    for(unsigned z=0;z<s.depth;z++) for(unsigned x=0;x<s.width;x++) {
        unsigned k=2*(z*s.width+x);
        Vec3 p[4];
        for(unsigned j=0;j<4;j++) {
            float u=s.origin.x+(x+(j&1))*s.cell,v=s.origin.z+(z+j/2)*s.cell;
            p[j]=(Vec3){u,height(u,v,context),v};
            if(!finite3(p[j])) return NULL;
        }
        m->faces[k]=triangle(p[0],p[1],p[2],s,k+1,x?k-1:UINT32_MAX,z?k+1-2*s.width:UINT32_MAX);
        m->faces[k+1]=triangle(p[3],p[2],p[1],s,k,x+1<s.width?k+2:UINT32_MAX,
            z+1<s.depth?k+2*s.width:UINT32_MAX);
    }
    return m;
}
unsigned nav_face(const NavMesh *m,Vec3 p) {
    NavSettings s=m->config;
    float x=(p.x-s.origin.x)/s.cell,z=(p.z-s.origin.z)/s.cell;
    if(!(x>=0 && z>=0 && x<s.width && z<s.depth)) return UINT32_MAX;
    unsigned u=(unsigned)x,v=(unsigned)z;
    return 2*(v*s.width+u)+(x-u+z-v>1);
}
bool nav_walkable(const NavMesh *m,Vec3 p) {
    if(!m) return false;
    unsigned i=nav_face(m,p);
    return i<m->count && passable(m->faces+i);
}
bool nav_block(NavMesh *m,unsigned x,unsigned z,bool blocked) {
    if(!m || x>=m->config.width || z>=m->config.depth) return false;
    Triangle *pair=m->faces+2*(z*m->config.width+x);
    if(pair->blocked!=blocked) m->revision++;
    pair[0].blocked=pair[1].blocked=blocked;
    return true;
}
