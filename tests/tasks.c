#include "s3de/jobs.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

static void compute(void *data,unsigned i) {
    unsigned *x=data;
    if(!i) x[0]++;
    else if(i<65) x[i]=x[0]+i;
    else {
        x[i]=0;
        for(unsigned j=1;j<65;j++) x[i]+=x[j];
    }
}
static void count_work(void *ctx,unsigned i) { ((unsigned *)ctx)[i]++; }
static void test_trace(Jobs *jobs) {
    JobSpan spans[1024];
    JobTrace trace;
    unsigned hits[127]={0},seen[127]={0};
    assert(jobs_trace(jobs,&trace,spans,1024));
    jobs_run(jobs,count_work,hits,127);
    jobs_run(jobs,count_work,hits,127);
    assert(trace.frequency && trace.count==254 && !trace.dropped);
    unsigned stolen=0;
    for(unsigned i=0;i<trace.count;i++) {
        JobSpan s=trace.spans[i];
        assert(s.end>=s.start && s.lane<4 && s.queue<4 && s.index<127);
        assert(s.index>=127*s.queue/4 && s.index<127*(s.queue+1)/4);
        seen[s.index]++;
        if(i>=127 && s.lane!=s.queue) stolen++;
    }
    assert(stolen==jobs_stolen(jobs));
    for(unsigned i=0;i<127;i++) assert(hits[i]==2 && seen[i]==2);
    assert(jobs_trace(jobs,&trace,spans,3));
    jobs_run(jobs,count_work,hits,127);
    assert(trace.count<=3 && trace.dropped+trace.count==127);
    assert(jobs_trace(jobs,NULL,NULL,0));
    puts("Worker trace, overflow and stolen job accounting OK");
}
void test_tasks(Jobs *jobs) {
    test_trace(jobs);
    Arena a;
    assert(arena_init(&a,16384));
    TaskGraph *g=tasks_create(&a,66,129);
    unsigned values[66]={0};
    for(unsigned i=0;i<66;i++) assert(tasks_add(g,compute,values,i)==i);
    for(unsigned i=1;i<65;i++) assert(tasks_after(g,i,0) && tasks_after(g,65,i));
    for(unsigned i=1;i<=128;i++) {
        assert(tasks_run(g,i==1?NULL:jobs));
        assert(values[65]==2080+i*64);
    }
    assert(tasks_after(g,0,65) && !tasks_run(g,jobs) && values[0]==128);
    arena_free(&a);
    puts("Dependency graph, parallel joins and cycle detection OK");
}
