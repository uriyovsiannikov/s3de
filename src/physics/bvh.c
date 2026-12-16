#include "internal.h"
#include <string.h>

static bool less(Split a,Split b) {
    return a.key==b.key?a.id<b.id:a.key<b.key;
}
static void median(Split *a,unsigned n) {
    unsigned lo=0,hi=n,mid=n/2;
    while(hi-lo>1) {
        unsigned pivot=lo+(hi-lo)/2;
        Split value=a[pivot];
        a[pivot]=a[hi-1];
        unsigned cut=lo;
        for(unsigned i=lo;i+1<hi;i++) {
            if(!less(a[i],value)) continue;
            Split tmp=a[cut];
            a[cut++]=a[i];
            a[i]=tmp;
        }
        a[hi-1]=a[cut];
        a[cut]=value;
        if(cut==mid) break;
        if(cut<mid) lo=cut+1;
        else hi=cut;
    }
}
// Index zero is the null link. The root is always one for nonempty trees.
static unsigned build(Physics *p,Split *items,unsigned n,unsigned parent) {
    World *w=p->world;
    unsigned index=++p->used;
    Node *node=&p->nodes[index];
    *node=(Node){.parent=parent,.entity=ENTITY_NONE};
    if(n==1) {
        unsigned id=items->id;
        p->leaf[id]=index;
        node->entity=(Entity){id,w->generation[id]};
        node->bounds=body_bounds(w->global[id],w->body[id].half);
        return index;
    }
    Vec3 first=w->global[items->id].position;
    Aabb centers={first,first};
    for(unsigned i=1;i<n;i++) {
        Vec3 pos=w->global[items[i].id].position;
        centers=merge_bounds(centers,(Aabb){pos,pos});
    }
    Vec3 span=sub3(centers.max,centers.min);
    unsigned axis=span.y>span.x?1:0;
    if(span.z>component(span,axis)) axis=2;
    for(unsigned i=0;i<n;i++) items[i].key=component(w->global[items[i].id].position,axis);
    median(items,n);
    node->left=build(p,items,n/2,index);
    node->right=build(p,items+n/2,n-n/2,index);
    node->bounds=merge_bounds(p->nodes[node->left].bounds,p->nodes[node->right].bounds);
    return index;
}
void bvh_refit(Physics *p,unsigned id) {
    World *w=p->world;
    Node *node=&p->nodes[p->leaf[id]];
    node->bounds=body_bounds(w->global[id],w->body[id].half);
    while(node->parent) {
        node=&p->nodes[node->parent];
        node->bounds=merge_bounds(p->nodes[node->left].bounds,p->nodes[node->right].bounds);
    }
}
bool physics_sync(Physics *p) {
    World *w=p->world;
    bool reuse=p->count && p->age<120;
    if(!column_commit(p->nodes,2*w->capacity*sizeof(Node)) ||
       !column_commit(p->order,w->capacity*sizeof(Split)) ||
       !column_commit(p->leaf,w->capacity*sizeof(unsigned))) return false;
    if(!update_transforms(w)) return false;
    unsigned count=0;
    for(unsigned i=0;i<w->capacity;i++) {
        if(!(w->mask[i]&COLLIDER)) continue;
        if(!valid_body(w->body[i])) return false;
        if(w->body[i].inverse_mass>0 && w->parent[i].id!=UINT32_MAX) return false;
        if(reuse && (i>=p->capacity || !p->leaf[i] ||
           p->nodes[p->leaf[i]].entity.generation!=w->generation[i])) reuse=false;
        p->order[count++].id=i;
    }
    if(reuse && count==p->count) {
        for(unsigned i=0;i<count;i++) {
            unsigned id=p->order[i].id;
            Node *node=p->nodes+p->leaf[id];
            Aabb box=body_bounds(w->global[id],w->body[id].half);
            if(memcmp(&box,&node->bounds,sizeof(box))) bvh_refit(p,id);
        }
        p->age++;
        return true;
    }
    memset(p->leaf,0,w->capacity*sizeof(unsigned));
    p->capacity=w->capacity;
    p->age=p->used=0;
    if(count) build(p,p->order,count,0);
    p->count=count;
    return true;
}
Physics *physics_create(Arena *a,World *w) {
    Physics *p=TAKE(a,Physics,1);
    if(!p) return NULL;
    *p=(Physics){.world=w};
    p->nodes=arena_column(a,2*w->limit*sizeof(Node));
    p->order=arena_column(a,w->limit*sizeof(Split));
    p->leaf=arena_column(a,w->limit*sizeof(unsigned));
    if(!p->nodes || !p->order || !p->leaf) return NULL;
    return physics_sync(p)?p:NULL;
}
