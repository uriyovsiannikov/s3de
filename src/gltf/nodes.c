#include "animation.h"
#include <stdlib.h>

static bool numbers(Json *list,float *out,unsigned count) {
    if(length_of(list)!=count) return false;
    for(Json *j=first(list);j<list->next;j=j->next) {
        char token[64],*end;
        if(j->length>=sizeof(token)) return false;
        memcpy(token,j->start,j->length);
        token[j->length]=0;
        *out=strtof(token,&end);
        if(end!=token+j->length || !isfinite(*out)) return false;
        out++;
    }
    return true;
}
static bool transform(Json *j,Node *n) {
    Json *p=field(j,"translation"),*q=field(j,"rotation"),*s=field(j,"scale");
    Json *matrix=field(j,"matrix");
    if(matrix) {
        float m[16];
        n->fixed=true;
        return !p && !q && !s && numbers(matrix,m,16) && matrix_from_gltf(m,&n->matrix);
    }
    float v[4];
    n->rest=transform_at((Vec3){0});
    if(p && !numbers(p,v,3)) return false;
    if(p) n->rest.position=(Vec3){v[0],v[1],-v[2]};
    if(q && !numbers(q,v,4)) return false;
    if(q) n->rest.rotation=(Quat){{-v[0],-v[1],v[2]},v[3]};
    if(s && !numbers(s,v,3)) return false;
    if(s) n->rest.scale=(Vec3){v[0],v[1],v[2]};
    return affine_local(n->rest,&n->world);
}
bool import_nodes(Arena *a,Document *d,AnimatedModel *m) {
    Json *list=field(d->root,"nodes");
    unsigned n=m->node_count=length_of(list);
    if(!n || n>65536) return false;
    m->nodes=TAKE(a,Node,n);
    m->order=TAKE(a,unsigned,n);
    Json **items=TAKE(a,Json*,n);
    if(!items || !m->nodes || !m->order) return false;
    Json *j=first(list);
    for(unsigned i=0;i<n;i++,j=j->next) {
        items[i]=j;
        m->nodes[i]=(Node){.parent=UINT32_MAX};
        if(j->type!='{' || !transform(j,m->nodes+i)) return false;
    }
    for(unsigned i=0;i<n;i++) {
        Json *children=field(items[i],"children");
        if(children && children->type!='[') return false;
        for(Json *c=first(children);c && c<children->next;c=c->next) {
            unsigned k=number(c,n);
            if(k>=n || m->nodes[k].parent!=UINT32_MAX) return false;
            m->nodes[k].parent=i;
        }
    }
    unsigned count=0;
    for(unsigned i=0;i<n;i++) if(m->nodes[i].parent==UINT32_MAX) m->order[count++]=i;
    for(unsigned i=0;i<count;i++) {
        Json *children=field(items[m->order[i]],"children");
        for(Json *c=first(children);c && c<children->next;c=c->next)
            m->order[count++]=number(c,n);
    }
    return count==n;
}
