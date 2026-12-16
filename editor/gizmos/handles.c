#include "../viewport/view.h"

static const unsigned color[]={0xffff6565,0xff65e39a,0xff559dff};
static float distance_to(Pixel a,Pixel b,float x,float y) {
    float u=b.x-a.x,v=b.y-a.y;
    float f=fmaxf(0,fminf(1,((x-a.x)*u+(y-a.y)*v)/fmaxf(.001f,u*u+v*v)));
    return hypotf(x-a.x-f*u,y-a.y-f*v);
}
static void outline(Editor *e,UI *ui,unsigned i) {
    Object *o=e->doc->items+i;
    if(!(o->mask&BOX)) return;
    Affine a=e->scene.world->global[e->scene.ids[i].id];
    Pixel p[8]; bool valid[8];
    Vec3 b=o->terrain?(Vec3){8,.1f,8}:o->box.size;
    for(int j=0;j<8;j++) {
        Vec3 local={j&1?b.x:-b.x,j&2?b.y:-b.y,j&4?b.z:-b.z};
        local=rotate3(axis_angle((Vec3){0,1,0},o->box.yaw),local);
        valid[j]=project(e,vadd(a.position,affine_vector(a,local)),p+j);
        for(int k=1;k<=4;k*=2) if((j&k) && valid[j] && valid[j-k])
            ui_line(ui,p[j].x,p[j].y,p[j-k].x,p[j-k].y,0xffffb647,1.5f);
    }
}
static int geometry(Editor *e,UI *ui,int x,int y) {
    if(!current(e) || e->running || e->game) return -1;
    Pixel p;
    Vec3 center=pivot(e,e->primary);
    if(!project(e,center,&p)) return -1;
    Mat4 view=view_matrix(e->camera);
    float size=transform_point(&view,center).z*142/e->viewport.h;
    int axis=-1;
    float best=9;
    for(int k=0;k<3;k++) {
        unsigned c=e->axis==k?0xffffdb65:color[k];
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
    if(ui) ui_circle(ui,p.x,p.y,5,0xffffffff,2);
    return axis;
}
int pick_axis(Editor *e,int x,int y) { return geometry(e,NULL,x,y); }
void handles(Editor *e,UI *ui) {
    if(!e->running) for(unsigned i=0;i<OBJECTS;i++) if(e->selected[i]) outline(e,ui,i);
    geometry(e,ui,0,0);
}
