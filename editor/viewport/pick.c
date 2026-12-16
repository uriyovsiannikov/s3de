#include "view.h"

Vec3 pivot(Editor *e,unsigned i) {
    Stage *s=shown(e);
    return s->world->global[s->ids[i].id].position;
}
bool project(Editor *e,Vec3 p,Pixel *out) {
    Area a=e->viewport;
    Mat4 v=view_matrix(e->camera);
    Vec3 local=transform_point(&v,p);
    if(local.z<.11f) return false;
    if(e->ortho) local.z=e->ortho;
    *out=(Pixel){a.w*.5f+local.x*a.h*.5f/local.z,a.h*.5f-local.y*a.h*.5f/local.z};
    return true;
}
Vec3 view_ray(Editor *e,int x,int y) {
    Area a=e->viewport;
    Vec3 local={(2.f*x-a.w)/a.h,1-2.f*y/a.h,1};
    return unit3(rotate3(orientation(e->camera),local));
}
static Vec3 inverse(Affine a,Vec3 d) {
    Vec3 x=cross3(a.y,a.z),y=cross3(a.z,a.x),z=cross3(a.x,a.y);
    return vscale((Vec3){dot3(x,d),dot3(y,d),dot3(z,d)},1/dot3(a.x,x));
}
void focus_object(Editor *e) {
    Object *o=current(e);
    if(!o) return;
    Vec3 size=o->box.size;
    float radius=sqrtf(dot3(size,size))*affine_stretch(shown(e)->world->global[shown(e)->ids[e->primary].id]);
    Vec3 dir=rotate3(orientation(e->camera),(Vec3){0,0,1});
    if(e->ortho) e->ortho=fmaxf(.1f,1.3f*radius);
    e->camera.position=vadd(pivot(e,e->primary),vscale(dir,-fmaxf(3,radius*2)));
    e->game=false;
}
Vec3 parent_vector(Editor *e,unsigned i,Vec3 delta) {
    unsigned parent=e->doc->items[i].parent;
    if(parent==NO_ID) return delta;
    Stage *s=&e->scene;
    return inverse(s->world->global[s->ids[parent].id],delta);
}
