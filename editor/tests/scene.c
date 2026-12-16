#include "../viewport/view.h"
#include "../ui/ui.h"

bool test_scene(Editor *e) {
    Pixel p;
    if(!project(e,pivot(e,6),&p) || pick_object(e,p.x,p.y)!=6) return false;
    select_region(e,(Area){0,0,e->viewport.w,e->viewport.h},false);
    if(!e->selected[6] || !e->selected[3] || e->selected[2]) return false;
    select_item(e,6,false);
    action(e,ORTHOGRAPHIC,0);
    action(e,GRID,0);
    if(!draw_view(e,0) || !project(e,pivot(e,6),&p) || pick_object(e,p.x,p.y)!=6) return false;
    wchar_t file[260];
    extern bool snapshot(Editor *,const wchar_t *);
    if(!file_join(file,e->exe,L"orthographic.bmp") || !snapshot(e,file)) return false;
    action(e,ORTHOGRAPHIC,0);
    action(e,GRID,0);
    select_item(e,3,false);
    edit_objects(e,UNPARENT,4);
    if(current(e)->parent!=4) return false;
    select_item(e,4,false);
    edit_objects(e,UNPARENT,3);
    if(current(e)->parent!=NO_ID) return false;
    history_move(e,-1);
    if(e->doc->items[3].parent!=2) return false;
    action(e,ADD_TERRAIN,0);
    if(!current(e) || !current(e)->terrain || !project(e,pivot(e,e->primary),&p)) return false;
    terrain_brush(e,p.x,p.y,false);
    checkpoint(e);
    if(e->doc->heights[144]<=0) return false;
    history_move(e,-1);
    if(e->doc->heights[144]) return false;
    history_move(e,-1);
    select_item(e,6,false);
    update_field(e,70,.5f);
    checkpoint(e);
    if(read_field(e,70)!=.5f || !draw_view(e,0)) return false;
    history_move(e,-1);
    history_reset(e);
    return true;
}
