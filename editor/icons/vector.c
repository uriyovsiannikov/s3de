#include "../ui/ui.h"

void icon(Editor *e,int id,int x,int y,unsigned c) {
    switch(id) {
    case LOGO_ICON: case CUBE: {
        int r=id==LOGO_ICON?11:7;
        POINT top[]={{x-r,y-r/2},{x,y-r},{x+r,y-r/2},{x,y}};
        POINT left[]={{x-r,y-r/2+1},{x-1,y+1},{x-1,y+r},{x-r,y+r/2}};
        POINT right[]={{x+1,y+1},{x+r,y-r/2+1},{x+r,y+r/2},{x+1,y+r}};
        polygon(e,top,4,c); polygon(e,left,4,id==LOGO_ICON?0x318cff:c);
        polygon(e,right,4,id==LOGO_ICON?0x2160c4:c);
        break;
    }
    case FOLDER_ICON:
        round_box(e,(Area){x-8,y-6,8,5},c,2);
        round_box(e,(Area){x-8,y-4,16,10},c,2); break;
    case BULB: case SUN_ICON:
        round_box(e,(Area){x-5,y-7,10,11},c,5);
        fill(e,(Area){x-2,y+5,4,2},c); break;
    case LAND_ICON: {
        POINT p[]={{x-8,y+5},{x-2,y-6},{x+2,y},{x+5,y-3},{x+9,y+5}};
        polygon(e,p,5,c); break;
    }
    case PAGE_ICON:
        round_box(e,(Area){x-6,y-7,12,15},c,2);
        for(int i=-3;i<5;i+=3) fill(e,(Area){x-3,y+i,7,1},PANEL);
        break;
    case CROSS_ICON:
        fill(e,(Area){x-6,y-1,12,2},c); fill(e,(Area){x-1,y-6,2,12},c); break;
    case PAUSE_ICON:
        fill(e,(Area){x-5,y-6,3,12},c); fill(e,(Area){x+2,y-6,3,12},c); break;
    case STOP_ICON: round_box(e,(Area){x-6,y-6,12,12},c,2); break;
    case DOWN_ICON: {
        POINT p[]={{x-4,y-2},{x+5,y-2},{x,y+3}};
        polygon(e,p,3,c); break;
    }
    default: {
        int r=id==RIGHT_ICON?4:6;
        POINT p[]={{x-r/2,y-r},{x+r,y},{x-r/2,y+r+1}};
        polygon(e,p,3,c);
        if(id==STEP_ICON) fill(e,(Area){x+6,y-6,2,12},c);
    }}
}
