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
bool population_place(Renderer *r,unsigned slot,const Placement *items,unsigned n) {
    if(!r || slot>=POPULATIONS || !items || !n) return false;
    Population *p=r->populations.slots+slot;
    ID3D11ShaderResourceView *view=NULL;
    if(n!=p->count || !buffer(r,items,sizeof(*items),n,&view)) return false;
    DROP(p->placements);
    p->placements=view;
    r->shadow_valid=false;
    return true;
}
void cluster_measure(ClusterBound *b,const MeshVertex *flat,unsigned width) {
    Vec3 center={0};
    for(unsigned j=0;j<width;j++) center=vadd(center,flat[j].position);
    center=vscale(center,1.f/width);
    float radius=0;
    for(unsigned j=0;j<width;j++) {
        Vec3 delta=vadd(flat[j].position,vscale(center,-1));
        radius=fmaxf(radius,dot3(delta,delta));
    }
    *b=(ClusterBound){.center=center,.radius=sqrtf(radius)};
}
static bool hierarchy(Renderer *r,const ClusterBound *leaves,unsigned n,ID3D11ShaderResourceView **out) {
    if(n<8) return buffer(r,leaves,sizeof(*leaves),n,out);
    unsigned parents=(n+7)/8;
    Arena a;
    if(!arena_init(&a,(n+parents)*sizeof(*leaves))) return false;
    ClusterBound *tree=TAKE(&a,ClusterBound,n+parents);
    memcpy(tree,leaves,n*sizeof(*leaves));
    for(unsigned i=0;i<parents;i++) {
        unsigned begin=i*8,end=min(n,begin+8);
        Vec3 center={0};
        for(unsigned j=begin;j<end;j++) center=vadd(center,leaves[j].center);
        center=vscale(center,1.f/(end-begin));
        float radius=0;
        for(unsigned j=begin;j<end;j++) {
            Vec3 delta=vadd(center,vscale(leaves[j].center,-1));
            radius=fmaxf(radius,sqrtf(dot3(delta,delta))+leaves[j].radius);
        }
        tree[n+i]=(ClusterBound){.center=center,.radius=radius+.0001f};
    }
    bool ok=buffer(r,tree,sizeof(*tree),n+parents,out);
    arena_free(&a);
    return ok;
}
bool population_upload(Renderer *r,unsigned slot,const MeshVertex *flat,const ClusterBound *bounds,
                       unsigned clusters,unsigned width,const Placement *items,unsigned n) {
    if((uint64_t)n*clusters>65535*64) return false;
    Population p={.count=n,.width=width,.clusters=clusters};
    bool ok=buffer(r,flat,sizeof(*flat),width*clusters,&p.vertices) &&
        hierarchy(r,bounds,clusters,&p.bounds) &&
        buffer(r,items,sizeof(*items),n,&p.placements) && population_buffers(r,&p);
    if(!ok) { clear(&p); return false; }
    population_clear(r,slot);
    r->populations.slots[slot]=p;
    return true;
}
bool population_set(Renderer *r,unsigned slot,const MeshVertex *v,unsigned nv,
                    const unsigned *idx,unsigned ni,const Placement *items,unsigned n) {
    if(!r || slot>=POPULATIONS || !v || !idx || !items || !n || !ni || ni%3 || ni>3000000) return false;
    Population p={.count=n,.width=ni<96?ni:96};
    p.clusters=(ni+p.width-1)/p.width;
    if((uint64_t)n*p.clusters>65535*64) return false;
    for(unsigned i=0;i<ni;i++) if(idx[i]>=nv) return false;
    Arena temp;
    unsigned count=p.width*p.clusters;
    if(!arena_init(&temp,count*sizeof(*v)+p.clusters*sizeof(ClusterBound))) return false;
    MeshVertex *flat=TAKE(&temp,MeshVertex,count);
    ClusterBound *bounds=TAKE(&temp,ClusterBound,p.clusters);
    for(unsigned i=0;i<p.clusters;i++) {
        unsigned base=i*p.width;
        for(unsigned j=0;j<p.width;j++) flat[base+j]=v[idx[min(base+j,ni-1)]];
        cluster_measure(bounds+i,flat+base,p.width);
    }
    bool ok=population_upload(r,slot,flat,bounds,p.clusters,p.width,items,n);
    arena_free(&temp);
    return ok;
}

bool population_foliage(Renderer *r,unsigned slot,bool enabled) {
    if(!r || slot>=POPULATIONS || !r->populations.slots[slot].count) return false;
    r->populations.slots[slot].foliage=enabled;
    return true;
}
