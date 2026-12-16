#include "pool.h"

typedef struct {
    Task task;
    void *context;
    unsigned index,first,inputs,remaining;
} Node;
typedef struct { unsigned node,next; } Edge;
struct TaskGraph {
    SRWLOCK lock;
    CONDITION_VARIABLE ready;
    Node *nodes;
    Edge *edges;
    unsigned *queue;
    unsigned capacity,edge_capacity,count,links,head,tail,finished;
    bool validated;
};

TaskGraph *tasks_create(Arena *a,unsigned nodes,unsigned edges) {
    if(!a || !nodes) return NULL;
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
static void execute(void *context,unsigned lane) {
    (void)lane;
    TaskGraph *g=context;
    AcquireSRWLockExclusive(&g->lock);
    while(g->finished<g->count) {
        if(g->head==g->tail) {
            SleepConditionVariableSRW(&g->ready,&g->lock,INFINITE,0);
            continue;
        }
        Node *n=g->nodes+g->queue[g->head++];
        ReleaseSRWLockExclusive(&g->lock);
        Arena *scratch=job_scratch();
        if(scratch) scratch->used=0;
        n->task(n->context,n->index);
        AcquireSRWLockExclusive(&g->lock);
        unsigned previous=g->tail;
        unlock_children(g,n);
        if(++g->finished==g->count || previous!=g->tail) WakeAllConditionVariable(&g->ready);
    }
    ReleaseSRWLockExclusive(&g->lock);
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
    unsigned lanes=jobs && jobs->workers?jobs->workers:1;
    jobs_run(jobs,execute,g,lanes<g->count?lanes:g->count);
    return true;
}
