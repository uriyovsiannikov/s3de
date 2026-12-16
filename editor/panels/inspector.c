#include "../ui/ui.h"

static void section(Editor *e,Area a,int y,const wchar_t *title,int component) {
    fill(e,(Area){a.x,y,a.w,28},RAISED);
    label(e,(Area){a.x+13,y,a.w-50,28},title,TEXT,e->bold,0);
    if(component && y>=a.y && y+28<a.y+a.h)
        button(e,(Area){a.x+a.w-34,y+2,26,23},L"−",REMOVE_COMPONENT,component,false);
}
static void row(Editor *e,Area a,int y,const wchar_t *name,int id,int count) {
    if(y<a.y || y+26>a.y+a.h) return;
    text_at(e,a.x+12,y,76,name,DIM);
    int width=(a.w-94)/count;
    unsigned colors[]={RED,GREEN,BLUE};
    for(int i=0;i<count;i++) numeric_field(e,(Area){a.x+84+i*width,y,width-3,24},id+i,
                                    read_field(e,id+i),count==3?colors[i]:MUTED);
}
void inspector(Editor *e,Area a) {
    Object *o=current(e);
    if(!o) { text_at(e,a.x+14,a.y+18,a.w-20,L"Select an object",DIM); return; }
    int y=a.y+10-e->scroll[INSPECTOR]*28;
    if(y>=a.y) {
        icon(e,CUBE,a.x+21,y+13,ACCENT);
        button(e,(Area){a.x+41,y,a.w-53,27},o->name,RENAME,0,false);
    }
    y+=39;
    section(e,a,y,L"Transform",0); y+=35;
    row(e,a,y,L"Position",0,3); y+=29;
    row(e,a,y,L"Rotation °",3,3); y+=29;
    row(e,a,y,L"Scale",6,3); y+=34;
    if(o->mask&BOX) {
        section(e,a,y,L"Mesh renderer",BOX); y+=34;
        if(y>=a.y && y+26<a.y+a.h) {
            text_at(e,a.x+12,y,70,L"Model",DIM);
            button(e,(Area){a.x+84,y,a.w-96,24},o->terrain?L"Terrain":*o->model?o->model:L"Cube",PANEL_TAB,PROJECT,false);
        }
        y+=29;
        row(e,a,y,L"Half size",9,3); y+=34;
        section(e,a,y,L"Material",0); y+=34;
        row(e,a,y,L"Color",12,3); y+=29;
        row(e,a,y,L"Metallic",15,1); y+=29;
        row(e,a,y,L"Roughness",16,1); y+=29;
        row(e,a,y,L"Emission",17,1); y+=29;
        row(e,a,y,L"UV repeat",18,1); y+=34;
    }
    if(o->mask&LIGHT) {
        section(e,a,y,L"Point light",LIGHT); y+=34;
        row(e,a,y,L"RGB",19,3); y+=29;
        row(e,a,y,L"Radius",22,1); y+=34;
    }
    if(o->mask&COLLIDER) {
        section(e,a,y,L"Physics",COLLIDER); y+=34;
        row(e,a,y,L"Bounds",23,3); y+=29;
        row(e,a,y,L"Inv. mass",26,1); y+=29;
        row(e,a,y,L"Bounce",27,1); y+=29;
        row(e,a,y,L"Velocity",28,3); y+=34;
    }
    if(y>=a.y && y+28<a.y+a.h) {
        if(*o->script) {
            button(e,(Area){a.x+12,y,a.w-57,26},o->script,OPEN_FILE,-1,false);
            button(e,(Area){a.x+a.w-39,y,27,26},L"×",OPEN_FILE,-2,false);
        } else button(e,(Area){a.x+12,y,a.w-24,26},L"Attach script…",PANEL_TAB,PROJECT,false);
    }
    y+=34;
    if(y>=a.y && y+30<a.y+a.h)
        button(e,(Area){a.x+12,y,a.w-24,28},L"+  Add component",MAIN_MENU,7,true);
    int max_scroll=max(0,(y+66+e->scroll[INSPECTOR]*28-a.y-a.h)/28);
    e->scroll[INSPECTOR]=min(max_scroll,e->scroll[INSPECTOR]);
}
