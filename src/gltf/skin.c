#include "animation.h"

static bool palette(Arena *a,Document *d,AnimatedModel *m,Json *node) {
    Json *id=field(node,"skin");
    Json *skin=element(field(d->root,"skins"),number(id,UINT32_MAX));
    Json *list=field(skin,"joints"),*bind=field(skin,"inverseBindMatrices");
    unsigned n=m->joint_count=id?length_of(list):1;
    if(!n || n>m->node_count) return false;
    m->joints=TAKE(a,Joint,n);
    unsigned char *seen=TAKE(a,unsigned char,m->node_count);
    if(!m->joints || !seen) return false;
    memset(seen,0,m->node_count);
    Access data;
    if(bind && (!accessor(d,bind,16,&data) || data.count!=n)) return false;
    Json *j=first(list);
    for(unsigned i=0;i<n;i++) {
        Joint *bone=m->joints+i;
        if(id) { bone->node=number(j,UINT32_MAX); j=j->next; }
        else bone->node=0;
        if(bone->node>=m->node_count || seen[bone->node]++) return false;
        if(bind) {
            float values[16];
            memcpy(values,data.p+i*data.stride,sizeof(values));
            if(!matrix_from_gltf(values,&bone->bind)) return false;
        } else affine_local(transform_at((Vec3){0}),&bone->bind);
    }
    return true;
}
static bool weights(Document *d,AnimatedModel *m,Json *p,unsigned start,unsigned *ids) {
    Json *attr=field(p,"attributes");
    Access pos,j,w;
    if(field(attr,"JOINTS_1") || field(attr,"WEIGHTS_1") ||
       !accessor(d,field(attr,"POSITION"),3,&pos) ||
       !accessor(d,field(attr,"JOINTS_0"),JOINT_IDS,&j) || j.count!=pos.count ||
       !accessor(d,field(attr,"WEIGHTS_0"),WEIGHTS,&w) || w.count!=pos.count) return false;
    for(unsigned i=start;i<m->mesh.nv;i++) {
        unsigned row=field(attr,"NORMAL")?i-start:ids[i-start];
        Influence *v=m->influences+i;
        *v=(Influence){0};
        float sum=0;
        for(unsigned k=0;k<4;k++) {
            memcpy(v->joint+k,j.p+row*j.stride+k*j.width,j.width);
            const unsigned char *src=w.p+row*w.stride+k*w.width;
            if(w.width==4) memcpy(v->weight+k,src,4);
            else {
                unsigned value=0;
                memcpy(&value,src,w.width);
                v->weight[k]=value/(w.width==1?255.f:65535.f);
            }
            if(v->joint[k]>=m->joint_count || !(v->weight[k]>=0 && v->weight[k]<=1)) return false;
            sum+=v->weight[k];
        }
        if(!sum) return false;
        for(unsigned k=0;k<4;k++) v->weight[k]/=sum;
    }
    return true;
}
bool import_skin(Arena *a,Document *d,AnimatedModel *m,Json *node) {
    Json *mesh=element(field(d->root,"meshes"),prop(node,"mesh",UINT32_MAX));
    Json *list=field(mesh,"primitives");
    MeshData size={0};
    if(!palette(a,d,m,node)) return false;
    for(Json *p=first(list);p && p<list->next;p=p->next)
        if(!primitive(d,p,&size,false,NULL)) return false;
    if(!size.nv) return false;
    m->mesh=(MeshData){TAKE(a,MeshVertex,size.nv),TAKE(a,unsigned,size.ni),0,0};
    m->output=TAKE(a,MeshVertex,size.nv);
    m->influences=TAKE(a,Influence,size.nv);
    size_t mark=a->used;
    unsigned *ids=TAKE(a,unsigned,size.nv);
    if(!m->mesh.vertices || !m->mesh.indices || !m->output || !m->influences || !ids) return false;
    for(Json *p=first(list);p<list->next;p=p->next) {
        unsigned start=m->mesh.nv;
        if(!primitive(d,p,&m->mesh,true,ids)) return false;
        if(field(node,"skin")) {
            if(!weights(d,m,p,start,ids)) return false;
        } else for(unsigned i=start;i<m->mesh.nv;i++) m->influences[i]=(Influence){.weight={1}};
    }
    a->used=mark;
    return true;
}
