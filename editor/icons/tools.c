#include "../ui/ui.h"

static void arc(Editor *e,int x,int y,int sign,unsigned c) {
    for(int i=0;i<28;i++) {
        float a=-1.87f+i*.145f,b=a+.145f;
        stroke(e,x+sign*lroundf(7*cosf(a)),y+lroundf(7*sinf(a)),
            x+sign*lroundf(7*cosf(b)),y+lroundf(7*sinf(b)),c);
    }
    POINT tip[]={{x-sign*9,y-7},{x-sign*2,y-11},{x-sign*2,y-3}};
    polygon(e,tip,3,c);
}
static void tool(Editor *e,int cmd,int x,int y,unsigned c) {
    if(cmd==ROTATE_TOOL || cmd==UNDO || cmd==REDO) {
        arc(e,x,y+1,cmd==REDO?-1:1,c);
    } else if(cmd==MOVE_TOOL) {
        stroke(e,x-7,y,x+7,y,c);
        stroke(e,x,y-7,x,y+7,c);
        for(int i=-1;i<=1;i+=2) {
            POINT a[]={{x+i*10,y},{x+i*5,y-3},{x+i*5,y+3}};
            POINT b[]={{x,y+i*10},{x-3,y+i*5},{x+3,y+i*5}};
            polygon(e,a,3,c); polygon(e,b,3,c);
        }
    } else {
        stroke(e,x-6,y+6,x+6,y-6,c);
        fill(e,(Area){x+2,y-8,7,7},c);
        fill(e,(Area){x-8,y+3,5,5},c);
    }
}
void transform_bar(Editor *e) {
    const wchar_t *names[]={L"Move",L"Rotate",L"Scale"};
    for(int i=0;i<5;i++) {
        int cmd=i<2?UNDO+i:MOVE_TOOL+i-2;
        bool active=cmd==e->tool;
        Area a=i<2?(Area){10+i*36,41,33,30}:(Area){95+(i-2)*81,41,78,30};
        unsigned c=active?ACCENT:TEXT;
        round_box(e,a,hover_color(e,a,active?ACTIVE:RAISED),5);
        tool(e,cmd,a.x+16,56,c);
        if(i>=2) label(e,(Area){a.x+29,41,47,30},names[i-2],c,e->bold,0);
        hit(e,a,cmd,0);
    }
    fill(e,(Area){86,46,1,20},LINE);
    button(e,(Area){342,41,66,30},e->layout.local?L"Local":L"Global",LOCAL_SPACE,0,e->layout.local);
}
