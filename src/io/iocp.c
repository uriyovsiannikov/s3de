#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/async.h"
#include "mount.h"

typedef struct Request {
    OVERLAPPED op;
    HANDLE file;
    uint64_t id;
    struct Request *next;
} Request;
struct IoQueue {
    HANDLE port;
    Request *slots,*free;
    unsigned capacity,pending;
    uint64_t serial;
};

IoQueue *io_create(Arena *a,unsigned capacity) {
    if(!a || !capacity) return NULL;
    IoQueue *q=TAKE(a,IoQueue,1);
    Request *slots=TAKE(a,Request,capacity);
    if(!q || !slots) return NULL;
    *q=(IoQueue){.capacity=capacity,.slots=slots};
    for(unsigned i=0;i<capacity;i++) {
        slots[i]=(Request){.next=q->free};
        q->free=&slots[i];
    }
    q->port=CreateIoCompletionPort(INVALID_HANDLE_VALUE,NULL,0,1);
    return q->port?q:NULL;
}
static uint64_t submit(IoQueue *q,const wchar_t *path,uint64_t offset,
                       void *data,unsigned bytes,bool write) {
    if(!q || !q->port || !q->free || !path || !data || !bytes) return 0;
    if(!write && !project_range(&path,&offset,bytes)) return 0;
    HANDLE f=CreateFileW(path,write?GENERIC_WRITE:GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,write?OPEN_ALWAYS:OPEN_EXISTING,FILE_FLAG_OVERLAPPED,NULL);
    if(f==INVALID_HANDLE_VALUE) return 0;
    Request *r=q->free;
    r->op=(OVERLAPPED){0};
    r->op.Offset=(DWORD)offset;
    r->op.OffsetHigh=(DWORD)(offset>>32);
    if(!CreateIoCompletionPort(f,q->port,0,0)) goto fail;
    BOOL ok=write?WriteFile(f,data,bytes,NULL,&r->op):ReadFile(f,data,bytes,NULL,&r->op);
    if(!ok && GetLastError()!=ERROR_IO_PENDING) goto fail;
    q->free=r->next;
    q->pending++;
    r->file=f;
    if(!++q->serial) ++q->serial;
    return r->id=q->serial;
fail:
    CloseHandle(f);
    return 0;
}
uint64_t io_read(IoQueue *q,const wchar_t *path,uint64_t at,void *dst,unsigned n) {
    return submit(q,path,at,dst,n,false);
}
uint64_t io_write(IoQueue *q,const wchar_t *path,uint64_t at,const void *src,unsigned n) {
    return submit(q,path,at,(void*)src,n,true);
}
bool io_cancel(IoQueue *q,uint64_t id) {
    if(!q || !id || !q->port) return false;
    for(unsigned i=0;i<q->capacity;i++) {
        Request *r=q->slots+i;
        if(r->id==id) return CancelIoEx(r->file,&r->op)!=0;
    }
    return false;
}
bool io_poll(IoQueue *q,unsigned ms,IoResult *out) {
    if(!q || !q->pending || !out) return false;
    OVERLAPPED *op=NULL;
    DWORD bytes=0;
    ULONG_PTR key;
    BOOL ok=GetQueuedCompletionStatus(q->port,&bytes,&key,&op,ms);
    if(!op) return false;
    Request *r=(Request*)op;
    *out=(IoResult){r->id,bytes,ok?0:GetLastError()};
    CloseHandle(r->file);
    r->id=0;
    r->next=q->free;
    q->free=r;
    q->pending--;
    return true;
}
void io_close(IoQueue *q) {
    if(!q || !q->port) return;
    for(unsigned i=0;i<q->capacity;i++) {
        Request *r=q->slots+i;
        if(r->id) CancelIoEx(r->file,&r->op);
    }
    IoResult result;
    while(q->pending) io_poll(q,INFINITE,&result);
    CloseHandle(q->port);
    q->port=NULL;
}
