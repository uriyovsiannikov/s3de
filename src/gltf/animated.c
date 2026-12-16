#include "animation.h"
#include "s3de/animation.h"

AnimatedModel *animation_load(Arena *a,const wchar_t *path,unsigned index) {
    if(!a || !path) return NULL;
    size_t mark=a->used;
    Document d;
    AnimatedModel *m=TAKE(a,AnimatedModel,1);
    if(!m) return NULL;
    *m=(AnimatedModel){0};
    if(document(a,path,&d) && import_nodes(a,&d,m) && index<m->node_count) {
        Json *node=element(field(d.root,"nodes"),index);
        if(import_skin(a,&d,m,node) && import_clips(a,&d,m)) {
            if(!field(node,"skin")) m->joints[0].node=index;
            if(animation_sample(m,0,0,false)) return m;
        }
    }
    a->used=mark;
    return NULL;
}
