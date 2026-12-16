#include "nav.h"
#include <float.h>

static void place(NavMesh *m,unsigned i,unsigned id) {
    m->heap[i]=id;
    m->faces[id].slot=i;
}
static void enqueue(NavMesh *m,unsigned id) {
    unsigned i=m->faces[id].slot;
    if(i==UINT32_MAX) i=m->used++;
    while(i) {
        unsigned parent=(i-1)/2;
        if(m->faces[m->heap[parent]].score<=m->faces[id].score) break;
        place(m,i,m->heap[parent]);
        i=parent;
    }
    place(m,i,id);
}
static unsigned pop(NavMesh *m) {
    unsigned best=m->heap[0],last=m->heap[--m->used],i=0;
    while(2*i+1<m->used) {
        unsigned child=2*i+1;
        if(child+1<m->used && m->faces[m->heap[child+1]].score<m->faces[m->heap[child]].score) child++;
        if(m->faces[last].score<=m->faces[m->heap[child]].score) break;
        place(m,i,m->heap[child]);
        i=child;
    }
    if(m->used) place(m,i,last);
    m->faces[best].closed=true;
    return best;
}
bool nav_path(NavMesh *m,Vec3 start,Vec3 goal,NavPath *path) {
    if(!path || !path->points) return false;
    path->next=path->count=path->revision=0;
    if(!nav_walkable(m,start) || !nav_walkable(m,goal)) return false;
    unsigned src=nav_face(m,start),dst=nav_face(m,goal);
    for(unsigned i=0;i<m->count;i++) {
        m->faces[i].cost=FLT_MAX;
        m->faces[i].slot=UINT32_MAX;
        m->faces[i].closed=false;
    }
    m->used=0;
    m->faces[src].cost=m->faces[src].score=0;
    enqueue(m,src);
    while(m->used) {
        unsigned id=pop(m);
        if(id==dst) break;
        Triangle *t=m->faces+id;
        for(unsigned j=0;j<3;j++) {
            unsigned k=t->adjacent[j];
            if(k==UINT32_MAX) continue;
            Triangle *v=m->faces+k;
            if(v->closed || !passable(v)) continue;
            float cost=t->cost+nav_distance(t->center,v->center);
            if(cost>=v->cost) continue;
            v->parent=id;
            v->cost=cost;
            v->score=cost+nav_distance(v->center,m->faces[dst].center);
            enqueue(m,k);
        }
    }
    if(!m->faces[dst].closed) return false;
    unsigned n=0;
    for(unsigned i=dst;i!=src;i=m->faces[i].parent) m->chain[n++]=i;
    unsigned count=0;
    do {
        if(count==path->capacity) return false;
        unsigned i=0;
        Vec3 point=goal;
        while(!nav_clear(m,start,point)) {
            if(i==n) return false;
            point=m->faces[m->chain[i++]].center;
        }
        path->points[count++]=start=point;
        n=i?i-1:0;
        if(i==1 && nav_distance(point,goal)>0) {
            if(count==path->capacity) return false;
            path->points[count++]=goal;
        }
    } while(n);
    path->count=count;
    path->revision=m->revision;
    path->goal=goal;
    return true;
}
