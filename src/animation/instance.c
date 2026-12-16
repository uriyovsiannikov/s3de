#include "model.h"
#include "s3de/animation.h"
#include <string.h>

AnimatedModel *animation_instance(Arena *a,const AnimatedModel *source) {
    if(!a || !source) return NULL;
    size_t mark=a->used;
    AnimatedModel *m=TAKE(a,AnimatedModel,1);
    if(!m) return NULL;
    *m=*source;
    m->nodes=TAKE(a,Node,m->node_count);
    m->joints=TAKE(a,Joint,m->joint_count);
    m->output=TAKE(a,MeshVertex,m->mesh.nv);
    if(!m->nodes || !m->joints || !m->output) {
        a->used=mark;
        return NULL;
    }
    memcpy(m->nodes,source->nodes,m->node_count*sizeof(Node));
    memcpy(m->joints,source->joints,m->joint_count*sizeof(Joint));
    memcpy(m->output,source->output,m->mesh.nv*sizeof(MeshVertex));
    return m;
}
