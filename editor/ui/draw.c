#include "ui.h"

static COLORREF rgb(unsigned c) { return RGB(c>>16,(c>>8)&255,c&255); }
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
void fill(Editor *e,Area a,unsigned c) {
    RECT r={a.x,a.y,a.x+a.w,a.y+a.h};
    SetDCBrushColor(e->dc,rgb(c));
    FillRect(e->dc,&r,GetStockObject(DC_BRUSH));
}
static void brush(Editor *e,unsigned c) {
    SelectObject(e->dc,GetStockObject(DC_BRUSH));
    SetDCBrushColor(e->dc,rgb(c));
    SelectObject(e->dc,GetStockObject(NULL_PEN));
}
void round_box(Editor *e,Area a,unsigned c,int radius) {
    brush(e,c);
    RoundRect(e->dc,a.x,a.y,a.x+a.w+1,a.y+a.h+1,radius*2,radius*2);
}
void polygon(Editor *e,POINT *p,int n,unsigned c) {
    brush(e,c);
    Polygon(e->dc,p,n);
}
void stroke(Editor *e,int x,int y,int u,int v,unsigned c) {
    SelectObject(e->dc,GetStockObject(DC_PEN));
    SetDCPenColor(e->dc,rgb(c));
    MoveToEx(e->dc,x,y,NULL); LineTo(e->dc,u,v);
}
void label(Editor *e,Area a,const wchar_t *s,unsigned c,HFONT f,int flags) {
    if(a.w<=0 || a.h<=0) return;
    RECT rect={a.x,a.y,a.x+a.w,a.y+a.h};
    SelectObject(e->dc,f);
    SetTextColor(e->dc,rgb(c));
    DrawTextW(e->dc,s,-1,&rect,DT_NOPREFIX|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|flags);
}
void text_at(Editor *e,int x,int y,int width,const wchar_t *s,unsigned c) {
    label(e,(Area){x,y,width,24},s,c,e->font,0);
}
void hit(Editor *e,Area a,int action,int value) {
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
