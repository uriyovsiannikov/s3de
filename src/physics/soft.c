#include "s3de/soft.h"

SoftBody *soft_create(Arena *arena,Vec3 start,unsigned w,unsigned h,unsigned d,float spacing) {
    if(!arena || !finite3(start) || !(spacing>0 && spacing<1e5f) ||
       w<2 || h<2 || !d || w>256 || h>256 || d>256 || w*h*d>262144) return NULL;
    unsigned n=w*h*d;
    SoftBody *b=TAKE(arena,SoftBody,1);
    SoftPoint *points=TAKE(arena,SoftPoint,n);
    SoftLink *links=TAKE(arena,SoftLink,n*13);
    if(!b || !points || !links) return NULL;
    *b=(SoftBody){points,links,n,0};
    for(unsigned i=0;i<n;i++) {
        int x=i%w,y=i/w%h,z=i/(w*h);
        Vec3 p=vadd(start,vscale((Vec3){x,-y,z},spacing));
        points[i]=(SoftPoint){p,p,1};
        for(int k=-1;k<=1;k++) for(int j=-1;j<=1;j++) for(int a=-1;a<=1;a++) {
            if((unsigned)(x+a)>=w || (unsigned)(y+j)>=h || (unsigned)(z+k)>=d) continue;
            unsigned to=(x+a)+w*((y+j)+h*(z+k));
            if(to>i) links[b->link_count++]=(SoftLink){i,to,spacing*sqrtf(a*a+j*j+k*k),false};
        }
    }
    return b;
}
bool soft_step(SoftBody *b,Vec3 gravity,float dt,float tear,HeightFn ground,void *ctx) {
    if(!b || !(dt>0 && dt<=.1f) || !finite3(gravity) || !(tear==0 || tear>1)) return false;
    for(unsigned i=0;i<b->count;i++) {
        SoftPoint *p=b->points+i;
        Vec3 old=p->point;
        if(p->weight>0) {
            Vec3 delta=vscale(vadd(old,vscale(p->last,-1)),.995f);
            p->point=vadd(old,vadd(delta,vscale(gravity,dt*dt)));
        }
        p->last=old;
    }
    for(unsigned pass=0;pass<6;pass++) {
        for(unsigned i=0;i<b->link_count;i++) {
            SoftLink *l=b->links+i;
            SoftPoint *a=b->points+l->a,*c=b->points+l->b;
            float total=a->weight+c->weight;
            if(l->torn || total<=0) continue;
            Vec3 v=vadd(c->point,vscale(a->point,-1));
            float length=sqrtf(dot3(v,v));
            if(tear && length>tear*l->rest) { l->torn=true; continue; }
            if(length<1e-7f) continue;
            Vec3 impulse=vscale(v,(length-l->rest)/(length*total));
            a->point=vadd(a->point,vscale(impulse,a->weight));
            c->point=vadd(c->point,vscale(impulse,-c->weight));
        }
        if(ground) for(unsigned i=0;i<b->count;i++) {
            SoftPoint *p=b->points+i;
            if(p->weight>0) p->point.y=fmaxf(p->point.y,ground(p->point.x,p->point.z,ctx));
        }
    }
    return true;
}
