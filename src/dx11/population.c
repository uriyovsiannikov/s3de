#include "internal.h"

static void clear(Population *p) {
    DROP(p->vertices); DROP(p->bounds); DROP(p->placements); DROP(p->visible);
    DROP(p->output); DROP(p->counts); DROP(p->args);
    *p=(Population){0};
}
void population_clear(Renderer *r,unsigned slot) {
    if(r && slot<POPULATIONS) clear(&r->populations.slots[slot]);
}
static bool buffer(Renderer *r,const void *data,unsigned stride,unsigned n,ID3D11ShaderResourceView **out) {
    ID3D11Buffer *b=NULL;
    D3D11_BUFFER_DESC desc={.ByteWidth=n*stride,.Usage=D3D11_USAGE_IMMUTABLE,
        .BindFlags=D3D11_BIND_SHADER_RESOURCE,.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED,
        .StructureByteStride=stride};
    D3D11_SUBRESOURCE_DATA init={.pSysMem=data};
    CHECK(DEV(CreateBuffer,&desc,&init,&b));
    D3D11_SHADER_RESOURCE_VIEW_DESC view={.ViewDimension=D3D11_SRV_DIMENSION_BUFFER,.Buffer.NumElements=n};
    CHECK(DEV(CreateShaderResourceView,(ID3D11Resource*)b,&view,out));
    DROP(b);
    return true;
fail:
    DROP(b);
    return false;
}
typedef struct { Vec3 center; float radius; } Bound;
bool population_set(Renderer *r,unsigned slot,const MeshVertex *v,unsigned nv,
                    const unsigned *idx,unsigned ni,const Placement *items,unsigned n) {
    if(!r || slot>=POPULATIONS || !v || !idx || !items || !n || !ni || ni%3 || ni>3000000) return false;
    Population p={.count=n,.width=ni<96?ni:96};
    p.clusters=(ni+p.width-1)/p.width;
    if((uint64_t)n*p.clusters>65535*64) return false;
    for(unsigned i=0;i<ni;i++) if(idx[i]>=nv) return false;
    Arena temp;
    unsigned count=p.width*p.clusters;
    if(!arena_init(&temp,count*sizeof(*v)+p.clusters*sizeof(Bound))) return false;
    MeshVertex *flat=TAKE(&temp,MeshVertex,count);
    Bound *bounds=TAKE(&temp,Bound,p.clusters);
    for(unsigned i=0;i<p.clusters;i++) {
        unsigned base=i*p.width;
        Vec3 center={0};
        for(unsigned j=0;j<p.width;j++) {
            flat[base+j]=v[idx[min(base+j,ni-1)]];
            center=vadd(center,flat[base+j].position);
        }
        center=vscale(center,1.f/p.width);
        float radius=0;
        for(unsigned j=0;j<p.width;j++) {
            Vec3 delta=vadd(flat[base+j].position,vscale(center,-1));
            radius=fmaxf(radius,dot3(delta,delta));
        }
        bounds[i]=(Bound){center,sqrtf(radius)};
    }
    bool ok=buffer(r,flat,sizeof(*flat),count,&p.vertices) &&
        buffer(r,bounds,sizeof(*bounds),p.clusters,&p.bounds) &&
        buffer(r,items,sizeof(*items),n,&p.placements) && population_buffers(r,&p);
    arena_free(&temp);
    if(!ok) { clear(&p); return false; }
    population_clear(r,slot);
    r->populations.slots[slot]=p;
    return true;
}

bool population_foliage(Renderer *r,unsigned slot,bool enabled) {
    if(!r || slot>=POPULATIONS || !r->populations.slots[slot].count) return false;
    r->populations.slots[slot].foliage=enabled;
    return true;
}
