#include "ui.h"

static HFONT face(int size,int weight) {
    return CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,
                       CLEARTYPE_QUALITY,0,L"Segoe UI");
}
void fonts(Editor *e,bool create) {
    if(!create) {
        DeleteObject(e->font); DeleteObject(e->small); DeleteObject(e->title); DeleteObject(e->bold);
        return;
    }
    e->font=face(14,400);
    e->small=face(12,500);
    e->bold=face(14,600);
    e->title=face(17,700);
}
void text_at(Editor *e,int x,int y,int width,const wchar_t *s,unsigned c) {
    label(e,(Area){x,y,width,24},s,c,e->font,0);
}
void hit(Editor *e,Area a,int action,int value) {
    a.x+=e->hit_offset;
    if(e->hit_count<HITS) e->hits[e->hit_count++]=(Hit){a,action,value};
}
Hit target(Editor *e,int x,int y) {
    for(int i=e->hit_count;i;i--) if(inside(e->hits[i-1].rect,x,y)) return e->hits[i-1];
    return (Hit){0};
}
void button(Editor *e,Area a,const wchar_t *s,int cmd,int value,bool on) {
    bool hover=inside(a,e->mx,e->my);
    round_box(e,a,on?ACTIVE:hover?HOVER:RAISED,4);
    label(e,a,s,on?ACCENT:TEXT,e->bold,DT_CENTER);
    hit(e,a,cmd,value);
}
