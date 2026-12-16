#include "access.h"

bool accessor(Document *d,Json *id,unsigned kind,Access *out) {
    Json *a=element(field(d->root,"accessors"),number(id,UINT32_MAX));
    Json *v=element(field(d->root,"bufferViews"),prop(a,"bufferView",UINT32_MAX));
    unsigned b=prop(v,"buffer",UINT32_MAX),type=prop(a,"componentType",0);
    unsigned components=kind==KEY_TIME?1:kind==JOINT_IDS || kind==WEIGHTS?4:kind;
    if(b>=d->count || field(a,"sparse") || !matches(field(a,"type"),
       components==1?"SCALAR":components==2?"VEC2":components==3?"VEC3":components==4?"VEC4":"MAT4")) return false;
    unsigned width=type==5121?1:type==5123?2:4;
    bool normalized=field(a,"normalized") && field(a,"normalized")->type=='t';
    if(kind==JOINT_IDS) {
        if(normalized || width==4) return false;
    } else if(kind==1) {
        if(normalized || (type!=5121 && type!=5123 && type!=5125)) return false;
    } else if(type!=5126) {
        if((kind!=2 && kind!=WEIGHTS) || !normalized || width==4) return false;
    } else if(normalized) return false;
    unsigned offset=prop(v,"byteOffset",0),len=prop(v,"byteLength",0);
    unsigned start=prop(a,"byteOffset",0),count=prop(a,"count",0);
    unsigned stride=prop(v,"byteStride",width*components);
    if(!count || stride<width*components || stride>252 || stride%width ||
       (uint64_t)offset+len>d->buffers[b].size ||
       start+(uint64_t)(count-1)*stride+width*components>len) return false;
    *out=(Access){d->buffers[b].data+offset+start,count,stride,width};
    return true;
}
