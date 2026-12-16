#include "s3de/widgets.h"
#include <wchar.h>

Panel ui_panel(UI *u,Pointer *p,Rect b) {
    ui_fill(u,b,0xed111c28);
    ui_fill(u,(Rect){b.x,b.y,3,b.h},0xff62efd0);
    return (Panel){u,p,{b.x+16,b.y+12,b.w-32,b.h-24}};
}
Rect ui_row(Panel *p,float h) {
    Rect b=p->content;
    b.h=fmaxf(0,fminf(b.h,h));
    p->content.y+=b.h+4;
    p->content.h-=b.h+4;
    return b;
}
static bool hover(Pointer *p,Rect b) {
    return p && p->x>=b.x && p->x<b.x+b.w && p->y>=b.y && p->y<b.y+b.h;
}
bool ui_button(Panel *p,const wchar_t *label,bool selected) {
    Rect b=ui_row(p,30);
    bool hot=hover(p->pointer,b);
    ui_fill(p->ui,b,hot?0xff345260:selected?0xff21544f:0xff202f40);
    b.x+=10; b.w-=16;
    ui_text(p->ui,b,label,selected?0xff80ffde:0xffedf5ff,false);
    return hot && p->pointer->clicked;
}
bool ui_list(Panel *p,const wchar_t *const *labels,unsigned count,unsigned *index) {
    unsigned old=*index;
    for(unsigned i=0;i<count;i++) if(ui_button(p,labels[i],i==old)) *index=i;
    return old!=*index;
}
bool ui_field(Panel *p,unsigned id,const wchar_t *s) {
    Rect b=ui_row(p,34);
    Pointer *mouse=p->pointer;
    if(!mouse || !id) return false;
    if(mouse->clicked && hover(mouse,b)) mouse->focus=id;
    bool active=mouse->focus==id;
    ui_fill(p->ui,b,0xff08131c);
    if(active) ui_fill(p->ui,(Rect){b.x,b.y+b.h-2,b.w,2},0xff62efd0);
    b.x+=10; b.w-=16;
    ui_text(p->ui,b,s,0xffffffff,false);
    return active;
}
bool ui_char(Pointer *p,unsigned id,wchar_t *s,size_t cap,wchar_t ch) {
    if(!id || p->focus!=id || !cap) return false;
    size_t n=wcslen(s);
    wchar_t high=p->pending;
    p->pending=0;
    if(ch==8 && n) {
        if(n>=2 && s[n-1]>=0xdc00 && s[n-1]<=0xdfff && s[n-2]>=0xd800 && s[n-2]<=0xdbff) n--;
        s[n-1]=0;
        return true;
    }
    if(ch<32 || n+1>=cap) return false;
    if(ch>=0xd800 && ch<=0xdbff) { p->pending=ch; return false; }
    if(ch>=0xdc00 && ch<=0xdfff) {
        if(!high || n+2>=cap) return false;
        s[n++]=high;
    }
    s[n]=ch; s[n+1]=0;
    return true;
}
