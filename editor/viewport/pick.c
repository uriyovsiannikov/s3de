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
    *out=(Pixel){a.w*.5f+local.x*a.h*.5f/local.z,a.h*.5f-local.y*a.h*.5f/local.z};
    return true;
}
Vec3 view_ray(Editor *e,int x,int y) {
    Area a=e->viewport;
    Vec3 local={(2.f*x-a.w)/a.h,1-2.f*y/a.h,1};
    return unit3(rotate3(orientation(e->camera),local));
}
static bool slab(float x,float v,float size,float *lo,float *hi) {
    if(fabsf(v)<.000001f) return fabsf(x)<=size;
    float a=(-size-x)/v,b=(size-x)/v;
    *lo=fmaxf(*lo,fminf(a,b)); *hi=fminf(*hi,fmaxf(a,b));
    return *lo<=*hi;
}
static Vec3 inverse(Affine a,Vec3 d) {
    Vec3 x=cross3(a.y,a.z),y=cross3(a.z,a.x),z=cross3(a.x,a.y);
    return vscale((Vec3){dot3(x,d),dot3(y,d),dot3(z,d)},1/dot3(a.x,x));
}
unsigned pick_object(Editor *e,int x,int y) {
    Vec3 ray=view_ray(e,x,y);
    unsigned best=NO_ID;
    float depth=1e8f;
    Stage *s=shown(e);
    for(unsigned i=0;i<OBJECTS;i++) {
        Object *o=e->doc->items+i;
        if(!(o->mask&(BOX|LIGHT))) continue;
        Affine a=s->world->global[s->ids[i].id];
        Vec3 from=inverse(a,vadd(e->camera.position,vscale(a.position,-1)));
        Vec3 dir=inverse(a,ray);
        Quat q=axis_angle((Vec3){0,1,0},-o->box.yaw);
        from=rotate3(q,from); dir=rotate3(q,dir);
        Vec3 b=o->terrain?(Vec3){8,.1f,8}:o->box.size;
        float lo=.1f,hi=depth;
        if(slab(from.x,dir.x,b.x,&lo,&hi) && slab(from.y,dir.y,b.y,&lo,&hi) &&
           slab(from.z,dir.z,b.z,&lo,&hi)) { best=i; depth=lo; }
    }
    return best;
}
void focus_object(Editor *e) {
    Object *o=current(e);
    if(!o) return;
    Vec3 size=o->box.size;
    float radius=sqrtf(dot3(size,size))*affine_stretch(shown(e)->world->global[shown(e)->ids[e->primary].id]);
    Vec3 dir=rotate3(orientation(e->camera),(Vec3){0,0,1});
    e->camera.position=vadd(pivot(e,e->primary),vscale(dir,-fmaxf(3,radius*2)));
    e->game=false;
}
Vec3 parent_vector(Editor *e,unsigned i,Vec3 delta) {
    unsigned parent=e->doc->items[i].parent;
    if(parent==NO_ID) return delta;
    Stage *s=&e->scene;
    return inverse(s->world->global[s->ids[parent].id],delta);
}
