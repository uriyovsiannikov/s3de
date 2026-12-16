#include "nav.h"
#include <float.h>

// In grid coordinates the triangle edges lie on x, z or x+z integer lines.
bool nav_clear(const NavMesh *m,Vec3 start,Vec3 goal) {
    if(!nav_walkable(m,start) || !nav_walkable(m,goal)) return false;
    NavSettings s=m->config;
    Vec3 a=vscale(vadd(start,vscale(s.origin,-1)),1/s.cell);
    Vec3 delta=vadd(goal,vscale(start,-1));
    Vec3 d=vscale(delta,1/s.cell);
    float p[]={a.x,a.z,a.x+a.z},v[]={d.x,d.z,d.x+d.z};
    double next[3],step[3];
    for(unsigned i=0;i<3;i++) {
        double edge=v[i]>0?floor(p[i])+1:ceil(p[i])-1;
        next[i]=v[i]?(edge-p[i])/v[i]:DBL_MAX;
        step[i]=v[i]?1/fabs(v[i]):DBL_MAX;
    }
    double t=0;
    while(t<1) {
        double end=fmin(1,fmin(next[0],fmin(next[1],next[2])));
        if(!nav_walkable(m,vadd(start,vscale(delta,(float)((end+t)*.5))))) return false;
        for(unsigned i=0;i<3;i++) if(next[i]<=end) next[i]+=step[i];
        t=end;
    }
    return true;
}
bool nav_follow(NavMesh *m,NavPath *p,Vec3 pos,Vec3 goal,float tolerance,Vec3 *waypoint) {
    if(!m || !p || !waypoint || !(tolerance>=0)) return false;
    if(p->revision!=m->revision || p->next>=p->count || nav_distance(goal,p->goal)>tolerance ||
       !nav_clear(m,pos,p->points[p->next])) {
        if(!nav_path(m,pos,goal,p)) return false;
    }
    while(p->next+1<p->count && nav_clear(m,pos,p->points[p->next+1])) p->next++;
    *waypoint=p->points[p->next];
    return true;
}
