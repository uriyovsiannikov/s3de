#include "nav.h"

static Vec3 toward(Vec3 from,Vec3 to) { return (Vec3){to.x-from.x,0,to.z-from.z}; }
Vec3 agent_steer(const NavMesh *m,const Agent *all,unsigned count,unsigned i,Flock f) {
    if(!all || i>=count || f.speed<=0) return (Vec3){0};
    Agent self=all[i];
    Vec3 goal=unit3(toward(self.position,f.goal));
    Vec3 direction=goal,center={0},alignment={0};
    for(unsigned j=0;j<count;j++) {
        if(i==j) continue;
        Vec3 d=toward(self.position,all[j].position);
        float distance=sqrtf(dot3(d,d));
        if(distance<f.separation) {
            Vec3 away=distance>0?vscale(d,-1/distance):(Vec3){i<j?-1:1,0,0};
            direction=vadd(direction,vscale(away,2*(1-distance/f.separation)));
        }
        if(all[j].group!=self.group || distance>12) continue;
        center=vadd(center,d);
        alignment=vadd(alignment,all[j].velocity);
    }
    alignment.y=0;
    direction=vadd(direction,vscale(unit3(center),f.cohesion));
    direction=vadd(direction,vscale(unit3(alignment),f.alignment));
    Vec3 velocity=vscale(unit3(direction),f.speed);
    if(!m) return velocity;
    for(int k=0;k<=8;k++) {
        float angle=((k+1)/2)*(k%2?1:-1)*.52f;
        Vec3 candidate=rotate3(axis_angle((Vec3){0,1,0},angle),velocity);
        if(nav_clear(m,self.position,vadd(self.position,vscale(candidate,.45f)))) return candidate;
    }
    return (Vec3){0};
}
