#include "../viewport/view.h"
#include "../ui/ui.h"

static void pointer(Editor *e,UINT msg,int x,int y) {
    SendMessageW(e->view,msg,0,MAKELPARAM(x,y));
}
bool test_viewport(Editor *e) {
    Camera before=e->camera;
    e->camera=(Camera){{0,100,-4},0,0};
    action(e,ADD_BOX,0);
    Object *o=current(e);
    if(!o) return false;
    o->transform.position=(Vec3){0,100,0};
    wcscpy(o->model,L"lantern.obj");
    checkpoint(e);
    int x=e->viewport.w/2,y=e->viewport.h/2;
    for(int i=0;i<2;i++) {
        e->ortho=i?4:0;
        int offset=e->viewport.h/10;
        if(!draw_view(e,0) || pick_object(e,x,y)!=e->primary ||
            pick_object(e,x+offset,y-offset)!=NO_ID) return false;
    }
    wchar_t file[260];
    extern bool snapshot(Editor *,const wchar_t *);
    if(!file_join(file,e->exe,L"silhouette.bmp") || !snapshot(e,file)) return false;
    action(e,SCALE_TOOL,0);
    pointer(e,WM_LBUTTONDOWN,x,y);
    if(e->axis!=3) return false;
    pointer(e,WM_MOUSEMOVE,x+40,y);
    pointer(e,WM_LBUTTONUP,x+40,y);
    Vec3 size=current(e)->transform.scale;
    if(size.x<=1 || size.y!=size.x || size.z!=size.x) return false;
    action(e,UNDO,0);
    action(e,MOVE_TOOL,0);
    pointer(e,WM_LBUTTONDOWN,x,y);
    pointer(e,WM_MOUSEMOVE,x+30,y-20);
    pointer(e,WM_LBUTTONUP,x+30,y-20);
    if(current(e)->transform.position.x<=0 || current(e)->transform.position.y<=100) return false;
    action(e,UNDO,0);
    action(e,UNDO,0);
    action(e,UNDO,0);
    e->camera=before;
    e->ortho=0;
    select_item(e,6,false);
    return draw_view(e,0);
}
