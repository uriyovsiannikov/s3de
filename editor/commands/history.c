#include "../core/editor.h"
#include <string.h>
static Document *state(History *h) { return h->states[(h->first+h->position)%HISTORY]; }
void history_reset(Editor *e) {
    History *h=&e->history;
    h->first=h->position=0;
    h->count=1;
    *state(h)=*e->doc;
    e->dirty=false;
}
void restore(Editor *e) {
    *e->doc=*state(&e->history);
    if(!sync_scene(e)) notice(e,L"Missing asset in history");
    for(unsigned i=0;i<OBJECTS;i++) if(!e->doc->items[i].mask) e->selected[i]=false;
    if(!current(e)) select_item(e,NO_ID,false);
}
void checkpoint(Editor *e) {
    History *h=&e->history;
    if(e->running || !memcmp(state(h),e->doc,sizeof(Document))) return;
    if(!sync_scene(e)) {
        restore(e);
        notice(e,L"Invalid change or missing resource. Change reverted.");
        return;
    }
    if(h->position==HISTORY-1) h->first=(h->first+1)%HISTORY;
    else h->position++;
    h->count=h->position+1;
    *state(h)=*e->doc;
    e->dirty=true;
}
void history_move(Editor *e,int dir) {
    History *h=&e->history;
    if(e->running || (dir<0?!h->position:h->position+1>=h->count)) return;
    h->position+=dir;
    restore(e);
    e->dirty=true;
    notice(e,dir<0?L"Undo":L"Redo");
}
