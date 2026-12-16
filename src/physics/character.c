#include "internal.h"

static void clip_velocity(Character *c,Vec3 normal) {
    float speed=dot3(normal,c->velocity);
    if(speed<0) c->velocity=sub3(c->velocity,vscale(normal,speed));
    if(normal.y>.5f && speed<=0) c->grounded=true;
}

bool character_step(const Physics *p,Character *c,Vec3 walk,float jump_speed,float gravity) {
    if(!p || !c || !finite3(c->center) || !finite3(c->velocity) || !finite3(walk) ||
       !finite3(c->half) || c->half.x<=0 || c->half.y<=0 || c->half.z<=0 ||
       !isfinite(jump_speed) || !isfinite(gravity) || gravity<0) return false;
    Character next=*c;
    next.velocity.x=walk.x;
    next.velocity.z=walk.z;
    if(next.grounded && jump_speed>0) next.velocity.y=jump_speed;
    next.velocity.y-=gravity*PHYSICS_DT;
    next.grounded=false;
    float time=PHYSICS_DT;
    RayHit hit;
    for(unsigned i=0;i<MAX_CONTACTS && time>0;i++) {
        if(penetration(p,next.center,c->half,UINT32_MAX,&hit)) {
            next.center=vadd(next.center,vscale(hit.normal,hit.distance+CONTACT_GAP));
        } else {
            Vec3 delta=vscale(next.velocity,time);
            if(!sweep(p,next.center,c->half,delta,1,UINT32_MAX,&hit)) {
                next.center=vadd(next.center,delta);
                break;
            }
            next.center=vadd(hit.point,vscale(hit.normal,CONTACT_GAP));
            time*=1-hit.distance;
        }
        clip_velocity(&next,hit.normal);
    }
    if(penetration(p,next.center,c->half,UINT32_MAX,&hit)) return false;
    *c=next;
    return true;
}
