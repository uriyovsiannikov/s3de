#include "rigid.h"

typedef struct { Vec3 center; float radius,half,weight; } Segment;

bool ragdoll_init(Ragdoll *d,Vec3 feet,float height,float mass) {
    if(!d || !finite3(feet) || !(height>0 && mass>0)) return false;
    float scale=height/1.8f;
    Segment parts[RAGDOLL_BODIES]={
        {{0,1.205f,0},.17f,.155f,44},{{0,1.67f,0},.13f,0,8}
    };
    Vec3 pivot[RAGDOLL_JOINTS]={{0,1.535f,0}};
    for(unsigned side=0;side<2;side++) {
        float sign=side?1:-1;
        unsigned i=2+side*4;
        parts[i]=(Segment){{sign*.254f,1.265f,0},.065f,.093f,4};
        parts[i+1]=(Segment){{sign*.254f,.94f,0},.056f,.101f,3};
        parts[i+2]=(Segment){{sign*.107f,.655f,0},.093f,.115f,11};
        parts[i+3]=(Segment){{sign*.107f,.216f,0},.078f,.138f,6};
        pivot[i-1]=(Vec3){sign*.22f,1.43f,0};
        pivot[i]=(Vec3){sign*.254f,1.102f,0};
        pivot[i+1]=(Vec3){sign*.107f,.87f,0};
        pivot[i+2]=(Vec3){sign*.107f,.435f,0};
    }
    for(unsigned i=0;i<RAGDOLL_BODIES;i++) {
        Segment p=parts[i];
        Convex shape={.type=SHAPE_CAPSULE,.rotation.w=1,.radius=p.radius*scale,
            .half.y=p.half*scale,.center=vadd(feet,vscale(p.center,scale))};
        if(!rigid_init(d->bodies+i,shape,mass*p.weight*.01f,(PhysicalMaterial){.65f,.04f}))
            return false;
        if(!i) continue;
        bool hinge=i>1 && (i&1);
        unsigned parent=hinge?i-1:0;
        d->joints[i-1]=(RigidJoint){.type=hinge?JOINT_HINGE:JOINT_BALL,.a=parent,.b=i,
            .anchor_a=vscale(diff(pivot[i-1],parts[parent].center),scale),
            .anchor_b=vscale(diff(pivot[i-1],p.center),scale),.axis_a={1,0,0},.axis_b={1,0,0}};
    }
    return true;
}
