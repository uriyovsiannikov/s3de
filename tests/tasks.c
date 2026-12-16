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
void test_tasks(Jobs *jobs) {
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
