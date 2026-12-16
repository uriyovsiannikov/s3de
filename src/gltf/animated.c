#include "animation.h"
#include "s3de/animation.h"

static AnimatedModel *load(Arena *a,const wchar_t *path,Buffer file,unsigned index) {
    size_t mark=a->used;
    Document d;
    AnimatedModel *m=TAKE(a,AnimatedModel,1);
    if(!m) return NULL;
    *m=(AnimatedModel){0};
    if((path?document(a,path,&d):parse_document(a,NULL,file,&d)) && import_nodes(a,&d,m) && index<m->node_count) {
        Json *node=element(field(d.root,"nodes"),index);
        if(import_skin(a,&d,m,node) && import_clips(a,&d,m)) {
            if(!field(node,"skin")) m->joints[0].node=index;
            if(animation_sample(m,0,0,false)) return m;
        }
    }
    a->used=mark;
    return NULL;
}

AnimatedModel *animation_load(Arena *a,const wchar_t *path,unsigned index) {
    return a && path?load(a,path,(Buffer){0},index):NULL;
}
AnimatedModel *animation_decode(Arena *a,const void *bytes,size_t size,unsigned index) {
    if(!a || !bytes || !size || size>UINT32_MAX) return NULL;
    return load(a,NULL,(Buffer){bytes,(unsigned)size},index);
}
