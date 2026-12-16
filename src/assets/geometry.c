#include "geometry.h"
#include <string.h>

typedef struct { unsigned key,vertex; } Cell;
static unsigned quantize(float p,float lo,float step) {
    return (unsigned)fminf(1023,fmaxf(0,roundf((p-lo)/step)));
}
// One shared grid for every meshlet at this depth keeps split edges coincident.
static unsigned simplify(const MeshVertex *v,unsigned nv,const unsigned *idx,unsigned ni,
                         Vec3 lo,float step,Cell *cells,unsigned mask,unsigned *map,
                         MeshVertex *dst,unsigned capacity) {
    memset(cells,0,(mask+1)*sizeof(*cells));
    for(unsigned i=0;i<nv;i++) {
        Vec3 p=v[i].position;
        unsigned key=1+quantize(p.x,lo.x,step)+(quantize(p.y,lo.y,step)<<10)+
                     (quantize(p.z,lo.z,step)<<20);
        unsigned j=(key*2654435761u)&mask;
        while(cells[j].key && cells[j].key!=key) j=(j+1)&mask;
        if(!cells[j].key) cells[j]=(Cell){key,i};
        map[i]=cells[j].vertex;
    }
    unsigned n=0;
    for(unsigned i=0;i<ni;i+=3) {
        unsigned a=map[idx[i]],b=map[idx[i+1]],c=map[idx[i+2]];
        if(a==b || b==c || c==a) continue;
        if(n+3>capacity) return 0;
        dst[n++]=v[a]; dst[n++]=v[b]; dst[n++]=v[c];
    }
    return n;
}
static GeoPage page(MeshVertex *vertices,unsigned n,float error) {
    return (GeoPage){n,geo_hash(vertices,n*sizeof(*vertices)),error};
}
bool geometry_cook(const wchar_t *path,const MeshVertex *v,unsigned nv,const unsigned *idx,unsigned ni) {
    if(!path || !v || !nv || nv>GEO_LIMIT || !idx || !ni || ni%3 || ni>GEO_LIMIT) return false;
    Vec3 lo=v[0].position,hi=lo;
    for(unsigned i=0;i<nv;i++) {
        Vec3 p=v[i].position;
        if(!isfinite(dot3(p,p))) return false;
        lo=(Vec3){fminf(lo.x,p.x),fminf(lo.y,p.y),fminf(lo.z,p.z)};
        hi=(Vec3){fmaxf(hi.x,p.x),fmaxf(hi.y,p.y),fmaxf(hi.z,p.z)};
    }
    for(unsigned i=0;i<ni;i++) if(idx[i]>=nv) return false;
    Arena a;
    unsigned slots=2;
    while(slots<2*nv) slots*=2;
    if(!arena_init(&a,slots*sizeof(Cell)+nv*4+ni*3*sizeof(MeshVertex))) return false;
    Cell *cells=TAKE(&a,Cell,slots);
    unsigned *map=TAKE(&a,unsigned,nv);
    MeshVertex *data=TAKE(&a,MeshVertex,ni*3);
    if(!cells || !map || !data) { arena_free(&a); return false; }
    GeoDirectory dir={.center=vscale(vadd(lo,hi),.5f)};
    Vec3 span=vadd(hi,vscale(lo,-1));
    float size=fmaxf(span.x,fmaxf(span.y,span.z));
    unsigned count=0,total=0;
    for(unsigned grid=2;size>0 && grid<=512;grid*=2) {
        float step=size/grid;
        unsigned n=simplify(v,nv,idx,ni,lo,step,cells,slots-1,map,data+total,ni*2-total);
        if(!n || n>ni*2/3 || (count && n<dir.pages[count-1].vertices*2)) continue;
        dir.pages[count++]=page(data+total,n,step*1.733f);
        total+=n;
    }
    for(unsigned i=0;i<ni;i++) data[total+i]=v[idx[i]];
    dir.pages[count++]=page(data+total,ni,0);
    dir.hash=geo_hash(&dir,offsetof(GeoDirectory,hash));
    unsigned bytes=(total+ni)*sizeof(*data);
    const Header *old=map_binary(path,GEO_TYPE);
    bool ok=old && old->count==count && old->bytes==sizeof(dir)+bytes &&
        !memcmp(old+1,&dir,sizeof(dir)) &&
        !memcmp((const unsigned char*)(old+1)+sizeof(dir),data,bytes);
    close_binary(old);
    if(!ok) ok=write_binary(path,GEO_TYPE,count,0,(Block){&dir,sizeof(dir)},(Block){data,bytes});
    arena_free(&a);
    return ok;
}
