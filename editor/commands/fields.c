#include "../ui/ui.h"

static Vec3 angles(Quat q) {
    float x=q.v.x,y=q.v.y,z=q.v.z,w=q.w;
    return vscale((Vec3){atan2f(2*(w*x+y*z),1-2*(x*x+y*y)),
        asinf(fmaxf(-1,fminf(1,2*(w*y-z*x)))),atan2f(2*(w*z+x*y),1-2*(y*y+z*z))},57.2957795f);
}
static float *axis(Vec3 *v,int i) { return !i?&v->x:i==1?&v->y:&v->z; }
static float *address(Editor *e,int id) {
    Object *o=current(e);
    if(id>=40 && id<=42) return axis(&e->doc->sun,id-40);
    if(id>=50 && id<50+STEPS) return &e->nodes[id-50].value;
    if(id==70) return o?&o->detail.coat:NULL;
    if(id==71) return o?&o->detail.coat_roughness:NULL;
    if(id==72) return o?&o->detail.anisotropy:NULL;
    if(id==73) return o?&o->detail.subsurface:NULL;
    if(!o || id<0 || id>=31) return NULL;
    if(id<3) return axis(&o->transform.position,id);
    if(id<6) return NULL;
    if(id<9) return axis(&o->transform.scale,id-6);
    if(id<12) return axis(&o->box.size,id-9);
    if(id<15) return axis(&o->box.color,id-12);
    if(id==15) return &o->surface.metallic;
    if(id==16) return &o->surface.roughness;
    if(id==17) return &o->material.emission;
    if(id==18) return &o->material.repeat;
    if(id<22) return axis(&o->light.color,id-19);
    if(id==22) return &o->light.radius;
    if(id<26) return axis(&o->body.half,id-23);
    if(id==26) return &o->body.inverse_mass;
    if(id==27) return &o->body.restitution;
    return axis(&o->body.velocity,id-28);
}
float read_field(Editor *e,int id) {
    if(id>=3 && id<=5 && current(e)) {
        Vec3 a=angles(current(e)->transform.rotation);
        return *axis(&a,id-3);
    }
    float *p=address(e,id);
    return p?*p:0;
}
void update_field(Editor *e,int id,float v) {
    if(e->running || !isfinite(v) || fabsf(v)>1e6f) return;
    if(id>=3 && id<=5 && current(e)) {
        Vec3 a=angles(current(e)->transform.rotation);
        *axis(&a,id-3)=v;
        a=vscale(a,.01745329252f);
        current(e)->transform.rotation=compose(axis_angle((Vec3){0,0,1},a.z),
            compose(axis_angle((Vec3){0,1,0},a.y),axis_angle((Vec3){1,0,0},a.x)));
        return;
    }
    float *p=address(e,id);
    if(!p) return;
    if((id>=6 && id<12) || (id>=23 && id<=25) || id==18) v=fmaxf(.001f,v);
    if((id>=12 && id<=27) || id>=70) v=fmaxf(id==72?-1:0,v);
    if((id>=12 && id<=16) || id==27 || id>=70) v=fminf(1,v);
    *p=v;
}
void numeric_field(Editor *e,Area a,int id,float v,unsigned c) {
    wchar_t text[40];
    swprintf(text,40,L"%.3g",v);
    round_box(e,a,inside(a,e->mx,e->my)?HOVER:BASE,3);
    fill(e,(Area){a.x,a.y+4,2,a.h-8},c);
    label(e,a,text,TEXT,e->font,DT_CENTER);
    hit(e,a,FIELD,id);
}
