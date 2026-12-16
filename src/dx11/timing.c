#include "internal.h"

Timeline renderer_timeline(const Renderer *r) { return r->timer.last; }

void timer_destroy(Timer *t) {
    for(unsigned i=0;i<4;i++) {
        DROP(t->ring[i].frequency);
        for(unsigned j=0;j<=PASS_COUNT;j++) DROP(t->ring[i].stamp[j]);
    }
    t->ready=false;
}
void timer_init(Renderer *r) {
    for(unsigned i=0;i<4;i++) {
        Sample *s=&r->timer.ring[i];
        D3D11_QUERY_DESC q={D3D11_QUERY_TIMESTAMP_DISJOINT,0};
        CHECK(DEV(CreateQuery,&q,&s->frequency));
        q.Query=D3D11_QUERY_TIMESTAMP;
        for(unsigned j=0;j<=PASS_COUNT;j++) CHECK(DEV(CreateQuery,&q,&s->stamp[j]));
    }
    r->timer.ready=true;
    return;
fail:
    timer_destroy(&r->timer);
}
#define ASYNC(q) ((ID3D11Asynchronous*)(q))
static bool read_sample(Renderer *r,Sample *s) {
    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT rate;
    UINT64 stamps[PASS_COUNT+1];
    if(CTX(GetData,ASYNC(s->frequency),&rate,sizeof(rate),D3D11_ASYNC_GETDATA_DONOTFLUSH)!=S_OK)
        return false;
    if(rate.Disjoint || !rate.Frequency) return true;
    for(unsigned i=0;i<=PASS_COUNT;i++) {
        if(CTX(GetData,ASYNC(s->stamp[i]),&stamps[i],8,D3D11_ASYNC_GETDATA_DONOTFLUSH)!=S_OK)
            return false;
        if(i) s->sample.gpu[i-1]=1000.0*(stamps[i]-stamps[i-1])/rate.Frequency;
    }
    if(s->sample.frame>r->timer.last.frame) r->timer.last=s->sample;
    return true;
}
void timer_begin(Renderer *r) {
    Timer *t=&r->timer;
    if(!t->ready) return;
    Sample *s=&t->ring[t->frame++%4];
    if(s->pending && !read_sample(r,s)) return;
    t->active=s;
    s->sample.frame=t->frame;
    CTX(Begin,ASYNC(s->frequency));
    CTX(End,ASYNC(s->stamp[0]));
    t->start=cpu_ms();
}
void timer_mark(Renderer *r,unsigned pass) {
    Timer *t=&r->timer;
    Sample *s=t->active;
    if(!s) return;
    CTX(End,ASYNC(s->stamp[pass+1]));
    double now=cpu_ms();
    s->sample.cpu[pass]=now-t->start;
    t->start=now;
    if(pass==PASS_COUNT-1) {
        CTX(End,ASYNC(s->frequency));
        s->pending=true;
        t->active=NULL;
    }
}
