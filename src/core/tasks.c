#include "pool.h"

typedef struct {
    Task task;
    void *context;
    unsigned index,first,inputs;
    atomic_uint remaining;
} Node;
typedef struct { unsigned node,next; } Edge;
struct TaskGraph {
    atomic_uint ready,finished;
    Node *nodes;
    Edge *edges;
    unsigned *queue;
    unsigned capacity,edge_capacity,count,links,head,tail;
    bool validated;
};

TaskGraph *tasks_create(Arena *a,unsigned nodes,unsigned edges) {
    if(!a || !nodes || nodes==UINT32_MAX) return NULL;
    TaskGraph *g=TAKE(a,TaskGraph,1);
    if(!g) return NULL;
    *g=(TaskGraph){.capacity=nodes,.edge_capacity=edges};
    g->nodes=TAKE(a,Node,nodes);
    g->edges=TAKE(a,Edge,edges);
    g->queue=TAKE(a,unsigned,nodes);
    return g->nodes && g->edges && g->queue?g:NULL;
}
unsigned tasks_add(TaskGraph *g,Task task,void *ctx,unsigned index) {
    if(!g || !task || g->count==g->capacity) return UINT32_MAX;
    g->validated=false;
    g->nodes[g->count]=(Node){task,ctx,index,UINT32_MAX,0,0};
    return g->count++;
}
bool tasks_after(TaskGraph *g,unsigned node,unsigned input) {
    if(!g || node>=g->count || input>=g->count || node==input || g->links==g->edge_capacity)
        return false;
    g->validated=false;
    g->edges[g->links]=(Edge){node,g->nodes[input].first};
    g->nodes[input].first=g->links++;
    g->nodes[node].inputs++;
    return true;
}
static void reset(TaskGraph *g) {
    g->head=g->tail=g->finished=0;
    for(unsigned i=0;i<g->count;i++) {
        Node *n=g->nodes+i;
        n->remaining=n->inputs;
        if(!n->remaining) g->queue[g->tail++]=i;
    }
}
static void unlock_children(TaskGraph *g,Node *n) {
    for(unsigned i=n->first;i!=UINT32_MAX;i=g->edges[i].next) {
        unsigned child=g->edges[i].node;
        if(!--g->nodes[child].remaining) g->queue[g->tail++]=child;
    }
}
// Nodes are published once per run. A popped ID cannot reappear until all
// workers join, so a failed compare/exchange cannot encounter an ABA cycle.
static void publish(TaskGraph *g,unsigned id) {
    unsigned top=atomic_load(&g->ready);
    do { g->queue[id]=top; } while(!atomic_compare_exchange_weak(&g->ready,&top,id));
    WakeByAddressSingle(&g->ready);
}
static unsigned take_ready(TaskGraph *g) {
    unsigned top=atomic_load(&g->ready);
    while(top<g->count) {
        unsigned next=g->queue[top];
        if(atomic_compare_exchange_weak(&g->ready,&top,next)) return top;
    }
    return top;
}
static void execute(void *context,unsigned lane) {
    (void)lane;
    TaskGraph *g=context;
    for(;;) {
        unsigned id=take_ready(g);
        if(id==UINT32_MAX) {
            if(atomic_load(&g->finished)==g->count) return;
            WaitOnAddress(&g->ready,&id,sizeof(id),INFINITE);
            continue;
        }
        if(id==g->count) return;
        Node *n=g->nodes+id;
        Arena *scratch=job_scratch();
        if(scratch) scratch->used=0;
        n->task(n->context,n->index);
        for(unsigned i=n->first;i!=UINT32_MAX;i=g->edges[i].next) {
            unsigned child=g->edges[i].node;
            if(atomic_fetch_sub(&g->nodes[child].remaining,1)==1) publish(g,child);
        }
        if(atomic_fetch_add(&g->finished,1)+1==g->count) {
            atomic_store(&g->ready,g->count);
            WakeByAddressAll(&g->ready);
            return;
        }
    }
}
bool tasks_run(TaskGraph *g,Jobs *jobs) {
    if(!g) return false;
    reset(g);
    if(!g->validated) {
        while(g->head<g->tail) unlock_children(g,g->nodes+g->queue[g->head++]);
        if(g->tail!=g->count) return false;
        g->validated=true;
        reset(g);
    }
    atomic_store(&g->ready,UINT32_MAX);
    for(unsigned i=g->count;i;i--) if(!g->nodes[i-1].inputs) publish(g,i-1);
    unsigned lanes=jobs && jobs->workers?jobs->workers:1;
    jobs_run(jobs,execute,g,lanes<g->count?lanes:g->count);
    return true;
}
