#include "disk.h"

static bool put(Arena *a,const void *src,size_t bytes) {
    void *p=arena_take(a,bytes,1);
    if(!p) return false;
    memcpy(p,src,bytes);
    return true;
}
#define WRITE(ptr,n) if(!put(&a,ptr,(size_t)(n)*sizeof(*(ptr)))) return false
bool animation_pack(Arena *scratch,const wchar_t *path,unsigned node,const wchar_t *output) {
    if(!scratch) return false;
    Arena a=*scratch;
    AnimatedModel *m=animation_load(&a,path,node);
    if(!m) return false;
    Counts c={m->mesh.nv,m->mesh.ni,m->node_count,m->joint_count,m->clip_count};
    size_t start=a.used;
    WRITE(m->mesh.vertices,c.nv);
    WRITE(m->mesh.indices,c.ni);
    WRITE(m->influences,c.nv);
    WRITE(m->order,c.nodes);
    for(unsigned i=0;i<c.nodes;i++) {
        Node n=m->nodes[i];
        BoneRecord b={n.rest,n.matrix,n.parent,n.fixed};
        WRITE(&b,1);
    }
    for(unsigned i=0;i<c.joints;i++) {
        BindRecord b={m->joints[i].node,m->joints[i].bind};
        WRITE(&b,1);
    }
    for(unsigned i=0;i<c.clips;i++) {
        Clip clip=m->clips[i];
        WRITE(&clip.count,1);
        for(unsigned j=0;j<clip.count;j++) {
            Track t=clip.tracks[j];
            KeyRecord k={t.node,t.path,t.mode,t.count};
            WRITE(&k,1);
            WRITE(t.times,t.count);
            WRITE(t.values,t.count*(t.mode==CUBIC_KEYS?3ull:1));
        }
    }
    return a.used-start<=UINT32_MAX && write_binary(output,S3_RIG,1,RIG_VERSION,
        (Block){&c,sizeof(c)},(Block){a.data+start,(unsigned)(a.used-start)});
}
