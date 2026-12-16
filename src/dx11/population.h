#pragma once
typedef struct {
    ID3D11ShaderResourceView *vertices,*bounds,*placements,*visible;
    ID3D11UnorderedAccessView *output,*counts;
    ID3D11Buffer *args;
    unsigned count,clusters,width;
    bool foliage;
} Population;
static inline unsigned population_stride(const Population *p) {
    return p->width | (p->foliage?0x80000000u:0);
}
typedef struct {
    Population slots[POPULATIONS];
    ID3D11ComputeShader *filter;
    ID3D11VertexShader *vs,*shadow;
} Populations;
bool population_buffers(Renderer *,Population *);
void population_draw(Renderer *,bool shadow);

typedef struct {
    Vec3 center;
    float radius;
    Vec3 anchor;
    float error,parent;
} ClusterBound;
void cluster_measure(ClusterBound *,const MeshVertex *,unsigned);
bool population_upload(Renderer *,unsigned,const MeshVertex *,const ClusterBound *,unsigned,unsigned,const Placement *,unsigned);
void population_submit(Renderer *,ID3D11DeviceContext *,Population *,bool,unsigned);
