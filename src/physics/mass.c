#include "rigid.h"

static Vec3 moments(Convex s,float mass) {
    float r=s.radius;
    if(s.type==SHAPE_SPHERE) {
        float i=.4f*mass*r*r;
        return (Vec3){i,i,i};
    }
    if(s.type==SHAPE_CAPSULE) {
        float h=s.half.y;
        float cylinder=mass*h/(h+2*r/3),caps=mass-cylinder;
        float axial=(.5f*cylinder+.4f*caps)*r*r;
        float transverse=cylinder*(r*r/4+h*h/3)+caps*(.4f*r*r+h*h+.75f*h*r);
        return (Vec3){transverse,axial,transverse};
    }
    Vec3 h=s.half;
    if(s.type==SHAPE_HULL) {
        h=(Vec3){0};
        for(unsigned j=0;j<s.count;j++) {
            Vec3 p=s.points[j];
            h.x=fmaxf(h.x,fabsf(p.x));
            h.y=fmaxf(h.y,fabsf(p.y));
            h.z=fmaxf(h.z,fabsf(p.z));
        }
    }
    Vec3 d={h.x*h.x,h.y*h.y,h.z*h.z};
    return vscale((Vec3){d.y+d.z,d.x+d.z,d.x+d.y},mass/3);
}
bool rigid_init(RigidBody *b,Convex s,float mass,PhysicalMaterial m) {
    if(!b || !convex_valid(&s) || !isfinite(mass) || mass<0 ||
       !isfinite(m.friction) || m.friction<0 || !(m.restitution>=0 && m.restitution<=1)) return false;
    RigidBody body={.shape=s,.material=m,.layer=1,.mask=~0u};
    if(mass) {
        Vec3 i=moments(s,mass);
        body.inverse_mass=1/mass;
        body.inverse_inertia=(Vec3){1/i.x,1/i.y,1/i.z};
        if(!finite3(body.inverse_inertia) || !isfinite(body.inverse_mass)) return false;
    }
    *b=body;
    return true;
}
void rigid_wake(RigidBody *b) {
    b->idle=0;
    b->sleeping=false;
}
void rigid_impulse(RigidBody *b,Vec3 point,Vec3 impulse) {
    if(!b->inverse_mass) return;
    if(b->sleeping && len2(impulse)>1e-12f) rigid_wake(b);
    b->velocity=vadd(b->velocity,vscale(impulse,b->inverse_mass));
    Vec3 torque=cross3(diff(point,b->shape.center),impulse);
    b->angular_velocity=vadd(b->angular_velocity,inertia(b,torque));
}
