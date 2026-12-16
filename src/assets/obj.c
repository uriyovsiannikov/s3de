#include "file.h"
#include "obj.h"
#include <string.h>

static bool parse_line(Obj *o,const char *s,bool count_only) {
    s=skip_space(s);
    if(!*s || *s=='#') return true;
    char tag=*s++;
    if(tag=='v' && (*s=='t' || *s=='n')) tag=*s++;
    else if(tag!='v' && tag!='f') return true;
    if(*s!=' ' && *s!='\t') return false;
    Attributes *a=&o->attr;
    if(tag=='f') {
        if(!count_only) return read_face(o,s);
        unsigned corners=0;
        s=skip_space(s);
        while(*s && *s!='#') {
            Corner k;
            if(!read_corner(&s,a->count,&k)) return false;
            corners++;
        }
        if(corners<3) return false;
        o->ni+=3*(corners-2);
        return true;
    }
    unsigned id=tag=='v'?++a->count.p:tag=='t'?++a->count.t:++a->count.n;
    if(count_only) return true;
    Vec3 v;
    if(!read_attribute(s,&v,tag=='t'?2:3)) return false;
    v.z=-v.z;
    if(tag=='t') a->t[id]=(Vec3){v.x,1-v.y,0};
    else if(tag=='v') a->p[id]=v;
    else {
        if(!(dot3(v,v)>0) || !isfinite(dot3(v,v))) return false;
        a->n[id]=unit3(v);
    }
    return true;
}
static bool parse(Obj *o,char *text,bool count_only) {
    if(!strncmp(text,"\xef\xbb\xbf",3)) text+=3;
    while(*text) {
        char *end=strchr(text,'\n');
        if(end) *end=0;
        if(!parse_line(o,text,count_only)) return false;
        if(!end) break;
        *end='\n';
        text=end+1;
    }
    return o->ni>0;
}
static bool prepare(Obj *o,Arena *arena) {
    Corner counts=o->attr.count;
    o->attr.p=TAKE(arena,Vec3,counts.p+1);
    o->attr.t=TAKE(arena,Vec3,counts.t+1);
    o->attr.n=TAKE(arena,Vec3,counts.n+1);
    o->vertices=TAKE(arena,MeshVertex,o->ni);
    o->indices=TAKE(arena,unsigned,o->ni);
    unsigned size=8;
    while(size<2*o->ni) size*=2;
    o->mask=size-1;
    o->slots=TAKE(arena,unsigned,size);
    if(!o->attr.p || !o->attr.t || !o->attr.n || !o->vertices || !o->indices || !o->slots)
        return false;
    memset(o->slots,0,size*sizeof(unsigned));
    o->attr.t[0]=(Vec3){0};
    o->attr.count=(Corner){0};
    o->ni=0;
    return true;
}
unsigned mesh_load_obj(Renderer *r,Arena *scratch,const wchar_t *path) {
    if(!r || !scratch || !path) return MAX_MESHES;
    Arena temp=*scratch;
    char *text=read_text(&temp,path);
    Obj o={0};
    if(!text || !parse(&o,text,true) || !prepare(&o,&temp) || !parse(&o,text,false))
        return MAX_MESHES;
    return mesh_upload(r,o.vertices,o.nv,o.indices,o.ni);
}
