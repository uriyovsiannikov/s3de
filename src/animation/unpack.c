#include "disk.h"

typedef struct { Arena *arena; const unsigned char *p; size_t left; } Reader;
static void *take(Reader *r,size_t bytes) {
    if(!bytes || bytes>r->left) return NULL;
    void *p=arena_take(r->arena,bytes,4);
    if(!p) return NULL;
    memcpy(p,r->p,bytes);
    r->p+=bytes; r->left-=bytes;
    return p;
}
#define READ(T,n) take(r,sizeof(T)*(size_t)(n))
static bool tracks(Reader *r,AnimatedModel *m) {
    for(unsigned i=0;i<m->clip_count;i++) {
        unsigned *n=READ(unsigned,1);
        if(!n || !*n || *n>3*m->node_count) return false;
        Clip *c=m->clips+i;
        *c=(Clip){TAKE(r->arena,Track,*n),*n,0};
        if(!c->tracks) return false;
        for(unsigned j=0;j<*n;j++) {
            KeyRecord *k=READ(KeyRecord,1);
            if(!k || k->node>=m->node_count || k->mode>CUBIC_KEYS || k->path>SCALE) return false;
            Track *t=c->tracks+j;
            *t=(Track){.node=k->node,.path=k->path,.mode=k->mode,.count=k->count};
            t->times=READ(float,k->count);
            size_t values=k->count*(k->mode==CUBIC_KEYS?3ull:1);
            t->values=READ(Quat,values);
            if(!t->times || !t->values) return false;
            for(unsigned x=0;x<t->count;x++) {
                float v=t->times[x];
                if(!isfinite(v) || v<0 || (x && v<=t->times[x-1])) return false;
            }
            for(size_t x=0;x<values;x++)
                if(!finite3(t->values[x].v) || !isfinite(t->values[x].w)) return false;
            c->duration=fmaxf(c->duration,t->times[t->count-1]);
        }
    }
    return true;
}
static AnimatedModel *decode(Reader *r) {
    Counts *c=READ(Counts,1);
    if(!c || !c->clips || !c->joints || c->nodes>65536 || c->joints>c->nodes || c->ni%3) return NULL;
    Arena *a=r->arena;
    AnimatedModel *m=TAKE(a,AnimatedModel,1);
    if(!m) return NULL;
    *m=(AnimatedModel){.node_count=c->nodes,.joint_count=c->joints,.clip_count=c->clips};
    m->mesh.vertices=READ(MeshVertex,c->nv);
    m->mesh.indices=READ(unsigned,c->ni);
    m->mesh.nv=c->nv; m->mesh.ni=c->ni;
    m->influences=READ(Influence,c->nv);
    m->order=READ(unsigned,c->nodes);
    m->nodes=TAKE(a,Node,c->nodes);
    m->joints=TAKE(a,Joint,c->joints);
    m->clips=TAKE(a,Clip,c->clips);
    m->output=TAKE(a,MeshVertex,c->nv);
    BoneRecord *nodes=READ(BoneRecord,c->nodes);
    BindRecord *bind=READ(BindRecord,c->joints);
    unsigned char *seen=TAKE(a,unsigned char,c->nodes);
    if(!m->mesh.vertices || !m->mesh.indices || !m->influences || !m->order || !m->output ||
       !m->nodes || !m->joints || !m->clips || !nodes || !bind || !seen) return NULL;
    memset(seen,0,c->nodes);
    for(unsigned i=0;i<c->nodes;i++) {
        unsigned id=m->order[i];
        if(id>=c->nodes || seen[id]) return NULL;
        BoneRecord b=nodes[id];
        if(b.parent!=UINT32_MAX && (b.parent>=c->nodes || !seen[b.parent])) return NULL;
        m->nodes[id]=(Node){.rest=b.rest,.matrix=b.matrix,.fixed=b.fixed!=0,.parent=b.parent};
        seen[id]=1;
    }
    for(unsigned i=0;i<c->joints;i++) {
        if(bind[i].node>=c->nodes) return NULL;
        m->joints[i]=(Joint){.node=bind[i].node,.bind=bind[i].bind};
    }
    for(unsigned i=0;i<c->ni;i++) if(m->mesh.indices[i]>=c->nv) return NULL;
    for(unsigned i=0;i<c->nv;i++) for(unsigned k=0;k<4;k++) {
        Influence v=m->influences[i];
        if(v.joint[k]>=c->joints || !(v.weight[k]>=0 && v.weight[k]<=1)) return NULL;
    }
    return tracks(r,m) && !r->left && animation_sample(m,0,0,false)?m:NULL;
}
AnimatedModel *animation_unpack(Arena *a,const void *bytes,size_t size) {
    const Header *h=bytes;
    if(!a || !h || !valid_binary(h,size,S3_RIG) || h->extra!=RIG_VERSION || h->count!=1) return NULL;
    size_t mark=a->used;
    Reader r={a,(const unsigned char*)(h+1),h->bytes};
    AnimatedModel *m=decode(&r);
    if(!m) a->used=mark;
    return m;
}
AnimatedModel *animation_open(Arena *a,const wchar_t *path) {
    const Header *h=map_binary(path,S3_RIG);
    if(!h) return NULL;
    AnimatedModel *m=animation_unpack(a,h,sizeof(*h)+h->bytes);
    close_binary(h);
    return m;
}
