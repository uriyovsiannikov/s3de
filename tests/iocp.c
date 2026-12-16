#include "s3de/async.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

void test_iocp(void) {
    Arena a;
    assert(arena_init(&a,4096));
    IoQueue *q=io_create(&a,2);
    IoResult event;
    const wchar_t *path=L"out\\ranges.bin";
    unsigned data[]={11,22,33,44},out[4]={0};
    assert(q && !io_poll(q,0,&event));
    assert(!io_read(q,L"out\\missing\\no-file",0,out,4));
    uint64_t x=io_write(q,path,0,data,8),y=io_write(q,path,8,data+2,8);
    assert(x && y && x!=y && !io_read(q,path,0,out,4));
    for(unsigned i=0;i<2;i++) {
        assert(io_poll(q,5000,&event) && !event.error && event.bytes==8);
        if(event.id==x) x=0;
        else if(event.id==y) y=0;
    }
    assert(!x && !y);
    x=io_read(q,path,4,out,12);
    assert(x && io_poll(q,5000,&event) && event.id==x && !event.error && event.bytes==12);
    assert(out[0]==22 && out[1]==33 && out[2]==44 && !io_cancel(q,x));
    y=io_read(q,path,0,out,16);
    io_cancel(q,y);
    assert(y && io_poll(q,5000,&event) && event.id==y);
    assert(event.error==995 || (!event.error && event.bytes==16));
    assert(io_read(q,path,0,out,16));
    io_close(q);
    assert(!io_read(q,path,0,out,4));
    arena_free(&a);
    puts("IOCP offsets, completion, cancellation and shutdown OK");
}
