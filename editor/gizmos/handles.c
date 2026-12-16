#include "../viewport/view.h"

static const unsigned color[]={0xffff6565,0xff65e39a,0xff559dff};
static float distance_to(Pixel a,Pixel b,float x,float y) {
    float u=b.x-a.x,v=b.y-a.y;
    float f=fmaxf(0,fminf(1,((x-a.x)*u+(y-a.y)*v)/fmaxf(.001f,u*u+v*v)));
    return hypotf(x-a.x-f*u,y-a.y-f*v);
}
static int geometry(Editor *e,UI *ui,int x,int y) {
    if(e->tool==SCULPT || !current(e) || e->running || e->game) return -1;
    Pixel p;
    Vec3 center=pivot(e,e->primary);
    if(!project(e,center,&p)) return -1;
    Mat4 view=view_matrix(e->camera);
    float size=(e->ortho?e->ortho:transform_point(&view,center).z)*142/e->viewport.h;
    int hover=ui?(e->drag?e->axis:geometry(e,NULL,e->mx-e->viewport.x,e->my-e->viewport.y)):-1;
    int axis=-1;
    float best=9;
    for(int k=0;k<3;k++) {
        unsigned c=hover==k?0xffffdb65:color[k];
        if(e->tool==ROTATE_TOOL) {
            Vec3 a=handle_axis(e,e->primary,(k+1)%3),b=handle_axis(e,e->primary,(k+2)%3);
            Pixel prev={0};
            for(int j=0;j<=48;j++) {
                float t=j*.130899694f;
                Vec3 offset=vadd(vscale(a,size*cosf(t)),vscale(b,size*sinf(t)));
                Pixel q;
                if(!project(e,vadd(center,offset),&q)) continue;
                if(j) {
                    if(ui) ui_line(ui,prev.x,prev.y,q.x,q.y,c,2);
                    float d=distance_to(prev,q,x,y);
                    if(d<best) { axis=k; best=d; }
                }
                prev=q;
            }
        } else {
            Pixel q;
            if(!project(e,vadd(center,vscale(handle_axis(e,e->primary,k),size)),&q)) continue;
            float d=distance_to(p,q,x,y);
            if(d<best) { axis=k; best=d; }
            if(!ui) continue;
            ui_line(ui,p.x,p.y,q.x,q.y,0xaa0d1520,5);
            ui_line(ui,p.x,p.y,q.x,q.y,c,3);
            if(e->tool==SCALE_TOOL) ui_fill(ui,(Rect){q.x-5,q.y-5,10,10},c);
            else {
                float a=atan2f(p.y-q.y,p.x-q.x);
                for(int s=-1;s<=1;s+=2)
                    ui_line(ui,q.x,q.y,q.x+11*cosf(a+s*.44f),q.y+11*sinf(a+s*.44f),c,3);
            }
        }
    }
    if(e->tool!=ROTATE_TOOL) {
        if(hypotf(x-p.x,y-p.y)<9) axis=3;
        if(ui) {
            ui_circle(ui,p.x,p.y,4,0xff142638,8);
            ui_circle(ui,p.x,p.y,7,hover==3?0xffffdb65:0xffffffff,2);
        }
    }
    if(ui && e->drag==3) {
        const wchar_t *names[]={L"X",L"Y",L"Z",L"All"};
        wchar_t value[56];
        swprintf(value,56,L"%ls    %+.3f %ls",names[e->axis],e->drag_amount,
            e->tool==ROTATE_TOOL?L"°":e->tool==MOVE_TOOL?L"m":L"");
        ui_fill(ui,(Rect){p.x+14,p.y+18,134,25},0xe5121924);
        ui_text(ui,(Rect){p.x+23,p.y+18,124,25},value,0xffffda8a,false);
    }
    return axis;
}
int pick_axis(Editor *e,int x,int y) { return geometry(e,NULL,x,y); }
void handles(Editor *e,UI *ui) {
    geometry(e,ui,0,0);
}
