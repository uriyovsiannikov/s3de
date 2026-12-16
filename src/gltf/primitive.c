#include "access.h"
#include <string.h>

static MeshVertex vertex(Access p,Access n,Access uv,unsigned i) {
    MeshVertex v={0};
    memcpy(&v.position,p.p+i*p.stride,12);
    if(n.p) memcpy(&v.normal,n.p+i*n.stride,12);
    if(uv.p) {
        const unsigned char *ptr=uv.p+i*uv.stride;
        if(uv.width==4) memcpy(&v.u,ptr,8);
        else {
            unsigned u=0,t=0;
            memcpy(&u,ptr,uv.width);
            memcpy(&t,ptr+uv.width,uv.width);
            float max_value=uv.width==1?255.f:65535.f;
            v.u=u/max_value;
            v.v=t/max_value;
        }
    }
    v.position.z=-v.position.z;
    v.normal.z=-v.normal.z;
    return v;
}
bool primitive(Document *d,Json *j,MeshData *m,bool fill,unsigned *source_ids) {
    Json *attr=field(j,"attributes");
    Access pos,n={0},uv={0},idx={0};
    if(prop(j,"mode",4)!=4 || !accessor(d,field(attr,"POSITION"),3,&pos)) return false;
    if(field(attr,"NORMAL") && (!accessor(d,field(attr,"NORMAL"),3,&n) || n.count!=pos.count))
        return false;
    if(field(attr,"TEXCOORD_0") && (!accessor(d,field(attr,"TEXCOORD_0"),2,&uv) ||
       uv.count!=pos.count)) return false;
    if(field(j,"indices") && !accessor(d,field(j,"indices"),1,&idx)) return false;
    unsigned count=idx.p?idx.count:pos.count;
    unsigned add=n.p?pos.count:count;
    if(count%3 || count>UINT32_MAX-m->ni || add>UINT32_MAX-m->nv) return false;
    if(fill) {
        MeshVertex *vertices=(MeshVertex*)m->vertices+m->nv;
        unsigned *indices=(unsigned*)m->indices+m->ni;
        if(n.p) for(unsigned i=0;i<pos.count;i++) vertices[i]=vertex(pos,n,uv,i);
        for(unsigned i=0;i<count;i+=3) {
            for(unsigned k=0;k<3;k++) {
                unsigned source=i+(k?3-k:0),id=0;
                if(idx.p) memcpy(&id,idx.p+source*idx.stride,idx.width);
                else id=source;
                if(id>=pos.count) return false;
                if(source_ids && !n.p) source_ids[i+k]=id;
                indices[i+k]=m->nv+(n.p?id:i+k);
                if(!n.p) vertices[i+k]=vertex(pos,n,uv,id);
            }
            if(!n.p) {
                Vec3 a=vscale(vertices[i].position,-1);
                Vec3 normal=unit3(cross3(vadd(vertices[i+1].position,a),vadd(vertices[i+2].position,a)));
                for(unsigned k=0;k<3;k++) vertices[i+k].normal=normal;
            }
        }
    }
    m->nv+=add;
    m->ni+=count;
    return true;
}
