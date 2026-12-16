#include "../core/editor.h"
#include <string.h>
static Document *state(History *h) { return h->states[(h->first+h->position)%HISTORY]; }
static bool record(Editor *e,History *h) {
    unsigned n=document_bytes(e->doc);
    if(!column_commit(state(h),n)) return false;
    memcpy(state(h),e->doc,n);
    h->sizes[(h->first+h->position)%HISTORY]=n;
    return true;
}
static unsigned bytes(History *h) { return h->sizes[(h->first+h->position)%HISTORY]; }
void history_reset(Editor *e) {
    History *h=&e->history;
    h->first=h->position=0;
    h->count=1;
    if(!record(e,h)) { h->count=0; notice(e,L"History unavailable"); }
    e->dirty=false;
}
void restore(Editor *e) {
    if(!e->history.count) return;
    unsigned n=bytes(&e->history);
    memset((char*)e->doc+n,0,sizeof(Document)-n);
    memcpy(e->doc,state(&e->history),n);
    if(!sync_scene(e)) notice(e,L"Missing asset in history");
    for(unsigned i=0;i<OBJECTS;i++) if(!e->doc->items[i].mask) e->selected[i]=false;
    if(!current(e)) select_item(e,NO_ID,false);
}
void checkpoint(Editor *e) {
    History *h=&e->history;
    if(e->running || !h->count || (bytes(h)==document_bytes(e->doc) && !memcmp(state(h),e->doc,bytes(h)))) return;
    if(!sync_scene(e)) {
        restore(e);
        notice(e,L"Invalid change or missing resource. Change reverted.");
        return;
    }
    History old=*h;
    if(h->position==HISTORY-1) h->first=(h->first+1)%HISTORY;
    else h->position++;
    h->count=h->position+1;
    if(!record(e,h)) { *h=old; restore(e); notice(e,L"History allocation failed"); return; }
    e->dirty=true;
}
void history_move(Editor *e,int dir) {
    History *h=&e->history;
    if(!h->count || e->running || (dir<0?!h->position:h->position+1>=h->count)) return;
    h->position+=dir;
    restore(e);
    e->dirty=true;
    notice(e,dir<0?L"Undo":L"Redo");
}
