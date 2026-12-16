#include "rigid.h"
bool fracture_box(const RigidBody *source,float impact,float strength,RigidBody out[8]) {
    if(!source || !out || source->shape.type!=SHAPE_BOX || !source->inverse_mass ||
       !(impact>=strength && strength>0 && isfinite(impact))) return false;
    RigidBody body=*source;
    Convex piece=body.shape;
    Vec3 h=piece.half=vscale(piece.half,.5f);
    for(unsigned i=0;i<8;i++) {
        Vec3 offset={i&1?h.x:-h.x,i&2?h.y:-h.y,i&4?h.z:-h.z};
        offset=rotate3(piece.rotation,offset);
        piece.center=vadd(body.shape.center,offset);
        if(!rigid_init(out+i,piece,.125f/body.inverse_mass,body.material)) return false;
        out[i].layer=body.layer;
        out[i].mask=body.mask;
        out[i].angular_velocity=body.angular_velocity;
        Vec3 expansion=vscale(unit3(offset),(impact-strength)*body.inverse_mass);
        out[i].velocity=vadd(speed_at(&body,piece.center),expansion);
    }
    return true;
}
