#include "../viewport/view.h"

Vec3 parent_vector(Editor *,unsigned,Vec3);
Vec3 handle_axis(Editor *e,unsigned i,int k) {
    if(!e->layout.local) return (Vec3){k==0,k==1,k==2};
    Affine a=e->scene.world->global[e->scene.ids[i].id];
    return unit3(k==0?a.x:k==1?a.y:a.z);
}
static Quat parent_rotation(Editor *e,unsigned i) {
    Quat q={{0},1};
    for(unsigned k=e->doc->items[i].parent;k<OBJECTS;k=e->doc->items[k].parent)
        q=compose(e->doc->items[k].transform.rotation,q);
    return q;
}
void drag_axis(Editor *e,int x,int y) {
    if(e->axis<0 || !current(e) || e->running) return;
    int k=e->axis;
    History *h=&e->history;
    Document *base=h->states[(h->first+h->position)%HISTORY];
    Vec3 dir=handle_axis(e,e->primary,k);
    float dx=x-e->sx,dy=y-e->sy;
    Vec3 at=e->drag_origin;
    Mat4 v=view_matrix(e->camera);
    Vec3 start=transform_point(&v,at);
    Vec3 d=transform_point(&v,vadd(at,dir));
    d=vadd(d,vscale(start,-1));
    float amount=(dx*d.x-dy*d.y)*2*(e->ortho?e->ortho:start.z)/(e->viewport.h*fmaxf(.08f,d.x*d.x+d.y*d.y));
    if(e->tool==ROTATE_TOOL) amount=(dx-dy)*.012f;
    if(e->tool==SCALE_TOOL) amount=(dx-dy)*.012f;
    if(e->layout.snap) {
        float step=e->tool==ROTATE_TOOL?.26179939f:e->tool==MOVE_TOOL?.5f:.1f;
        amount=roundf(amount/step)*step;
    }
    for(unsigned i=0;i<OBJECTS;i++) if(e->selected[i]) {
        Object *o=e->doc->items+i;
        bool nested=false;
        for(unsigned j=o->parent;j<OBJECTS;j=e->doc->items[j].parent) if(e->selected[j]) nested=true;
        if(nested) continue;
        Transform t=base->items[i].transform;
        if(e->tool==MOVE_TOOL) t.position=vadd(t.position,parent_vector(e,i,vscale(dir,amount)));
        if(e->tool==ROTATE_TOOL) {
            Vec3 axis={k==0,k==1,k==2};
            Quat parent=parent_rotation(e,i);
            if(!e->layout.local) axis=rotate3((Quat){vscale(parent.v,-1),parent.w},axis);
            Quat q=axis_angle(axis,amount);
            t.rotation=e->layout.local?compose(t.rotation,q):compose(q,t.rotation);
        }
        if(e->tool==SCALE_TOOL) {
            Vec3 local=unit3(parent_vector(e,i,dir));
            local=rotate3((Quat){vscale(t.rotation.v,-1),t.rotation.w},local);
            t.scale.x=fmaxf(.01f,t.scale.x+amount*local.x*local.x);
            t.scale.y=fmaxf(.01f,t.scale.y+amount*local.y*local.y);
            t.scale.z=fmaxf(.01f,t.scale.z+amount*local.z*local.z);
        }
        o->transform=t;
    }
    sync_scene(e);
}
