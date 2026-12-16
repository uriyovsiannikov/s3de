#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/background.h"

static DWORD WINAPI run_background(void *context) {
    Background *b=context;
    b->task(b->context,0);
    return 0;
}
bool background_start(Background *b,Task task,void *context) {
    if(!b || b->thread || !task) return false;
    b->task=task;
    b->context=context;
    b->thread=CreateThread(NULL,0,run_background,b,0,NULL);
    return b->thread!=NULL;
}
static bool finish(Background *b,DWORD timeout) {
    if(!b || !b->thread) return true;
    if(WaitForSingleObject(b->thread,timeout)!=WAIT_OBJECT_0) return false;
    CloseHandle(b->thread);
    b->thread=NULL;
    return true;
}
bool background_poll(Background *b) { return finish(b,0); }
void background_join(Background *b) { finish(b,INFINITE); }
