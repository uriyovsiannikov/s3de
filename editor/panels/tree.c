#include "../ui/ui.h"

static void rows(Editor *e,Area a,unsigned parent,int depth,int *line) {
    for(unsigned i=0;i<OBJECTS;i++) {
        Object *o=e->doc->items+i;
        if(!o->mask || o->parent!=parent) continue;
        bool children=false;
        for(int j=0;j<OBJECTS;j++)
            if(e->doc->items[j].mask && e->doc->items[j].parent==i) { children=true; break; }
        if(!*e->filter || FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,FIND_FROMSTART|NORM_IGNORECASE,
            o->name,-1,e->filter,-1,NULL,NULL,NULL,0)>=0) {
            int y=a.y+(*line-e->scroll[TREE])*26;
            (*line)++;
            if(y>=a.y && y+26<=a.y+a.h) {
                Area row={a.x+5,y,a.w-10,25};
                int x=a.x+15+min(depth,6)*14;
                if(e->selected[i] || inside(row,e->mx,e->my)) round_box(e,row,e->selected[i]?ACTIVE:HOVER,3);
                hit(e,row,SELECT_ROW,i);
                if(children) {
                    icon(e,e->collapsed[i]?RIGHT_ICON:DOWN_ICON,x,y+13,DIM);
                    hit(e,(Area){x-8,y,17,25},FOLD_ROW,i);
                }
                int glyph=o->terrain?LAND_ICON:o->mask&LIGHT?BULB:o->mask&BOX?CUBE:FOLDER_ICON;
                icon(e,glyph,x+19,y+13,*e->doc->items[i].prefab?0x68dcd8:glyph==BULB?AMBER:glyph==FOLDER_ICON?ACCENT:DIM);
                text_at(e,x+34,y,a.x+a.w-x-44,o->name,e->selected[i]?0xc9e6ff:TEXT);
            }
        }
        if(children && (!e->collapsed[i] || *e->filter)) rows(e,a,i,depth+1,line);
    }
}
void tree_panel(Editor *e,Area a) {
    int x=a.x+9,y=a.y+9;
    Area search={x,y,a.w-57,27};
    round_box(e,search,BASE,4);
    text_at(e,x+9,y+1,search.w-14,*e->filter?e->filter:L"Search objects",*e->filter?TEXT:MUTED);
    hit(e,search,SEARCH,0);
    button(e,(Area){a.x+a.w-40,y,31,27},L"+",MAIN_MENU,3,true);
    int line=0;
    rows(e,(Area){a.x,y+36,a.w,a.h-47},NO_ID,0,&line);
    e->scroll[TREE]=min(e->scroll[TREE],max(0,line-(a.h-47)/26));
}
