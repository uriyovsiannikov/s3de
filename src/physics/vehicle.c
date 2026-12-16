#include "rigid.h"
bool wheel_step(RigidBody *b,Wheel wheel,HeightFn height,void *ctx,float dt) {
    if(!b || !b->inverse_mass || !height || !(dt>0 && dt<=.1f) ||
       !(wheel.radius>0 && wheel.travel>0 && wheel.spring>0 && wheel.grip>=0 && wheel.damping>=0 &&
         wheel.brake>=0) || !finite3(wheel.mount) || !isfinite(wheel.steering+wheel.drive)) return false;
    Quat q=b->shape.rotation;
    Vec3 mount=vadd(b->shape.center,rotate3(q,wheel.mount));
    float y=height(mount.x,mount.z,ctx);
    float compression=fminf(wheel.travel,y+wheel.radius+wheel.travel-mount.y);
    if(compression<=0 || !isfinite(y)) return false;
    Vec3 point={mount.x,y,mount.z};
    Vec3 v=speed_at(b,point);
    float force=fmaxf(0,compression*wheel.spring-v.y*wheel.damping);
    Vec3 forward=rotate3(q,(Vec3){sinf(wheel.steering),0,cosf(wheel.steering)});
    forward.y=0;
    forward=unit3(forward);
    Vec3 side={forward.z,0,-forward.x};
    float lateral=-dot3(v,side)/fmaxf(.00001f,dt*response(b,point,side));
    float brake=-dot3(v,forward)/fmaxf(.00001f,dt*response(b,point,forward));
    float torque=wheel.drive/wheel.radius+fminf(wheel.brake,fmaxf(-wheel.brake,brake));
    Vec3 traction=vadd(vscale(side,lateral),vscale(forward,torque));
    float gain=fminf(1,force*wheel.grip/fmaxf(.001f,sqrtf(len2(traction))));
    Vec3 load=vadd((Vec3){0,force,0},vscale(traction,gain));
    rigid_impulse(b,point,vscale(load,dt));
    return true;
}
bool buoyancy_step(RigidBody *b,float water,float density,float gravity,float drag,float dt) {
    if(!b || !b->inverse_mass || b->shape.type!=SHAPE_BOX || !(dt>0 && dt<=.1f) ||
       !(density>0 && gravity>0 && drag>=0) || !isfinite(water+density+gravity+drag)) return false;
    Vec3 h=b->shape.half;
    float volume=h.x*h.y*h.z;
    for(unsigned i=0;i<8;i++) {
        Vec3 offset={i&1?h.x:-h.x,i&2?h.y:-h.y,i&4?h.z:-h.z};
        Vec3 point=vadd(b->shape.center,rotate3(b->shape.rotation,vscale(offset,.5f)));
        float wet=fminf(1,fmaxf(0,.5f+(water-point.y)/h.y));
        Vec3 force=vadd((Vec3){0,density*gravity*volume,0},vscale(speed_at(b,point),-drag));
        rigid_impulse(b,point,vscale(force,wet*dt));
    }
    return true;
}
