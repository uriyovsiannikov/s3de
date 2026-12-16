#include "rigid.h"

static void pair_impulse(RigidBody *a,RigidBody *b,Vec3 p,Vec3 j) {
    rigid_impulse(a,p,neg(j));
    rigid_impulse(b,p,j);
}
void resolve_contact(RigidBody *a,RigidBody *b,Contact c) {
    float ia=a->inverse_mass,ib=b->inverse_mass;
    if(ia+ib==0) return;
    Vec3 n=c.normal,p=c.point;
    Vec3 dv=diff(speed_at(a,p),speed_at(b,p));
    float speed=dot3(dv,n);
    if(speed>0) {
        float e=speed<.4f?0:fmaxf(a->material.restitution,b->material.restitution);
        float j=(1+e)*speed/(response(a,p,n)+response(b,p,n));
        pair_impulse(a,b,p,vscale(n,j));
        dv=diff(speed_at(a,p),speed_at(b,p));
        Vec3 tangent=diff(dv,vscale(n,dot3(dv,n)));
        if(len2(tangent)>1e-12f) {
            Vec3 t=unit3(tangent);
            float limit=j*sqrtf(a->material.friction*b->material.friction);
            float jt=dot3(dv,t)/(response(a,p,t)+response(b,p,t));
            pair_impulse(a,b,p,vscale(t,fminf(limit,jt)));
        }
    }
    Vec3 correction=vscale(n,.85f*fmaxf(0,c.depth-.0001f)/(ia+ib));
    a->shape.center=diff(a->shape.center,vscale(correction,ia));
    b->shape.center=vadd(b->shape.center,vscale(correction,ib));
}

void terrain_contact(RigidBody *b,HeightFn height,void *context,PhysicalMaterial material) {
    Vec3 center=b->shape.center;
    float x=center.x,z=center.z,h=.05f;
    float dx=height(x+h,z,context)-height(x-h,z,context);
    float dz=height(x,z+h,context)-height(x,z-h,context);
    Vec3 normal=unit3((Vec3){dx,-2*h,dz});
    Vec3 foot=convex_support(&b->shape,normal);
    float depth=(height(foot.x,foot.z,context)-foot.y)*-normal.y;
    if(depth>0) {
        RigidBody ground={.material=material,.shape.rotation.w=1};
        resolve_contact(b,&ground,(Contact){normal,foot,depth});
    }
}
