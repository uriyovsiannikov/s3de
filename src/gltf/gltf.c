#include "access.h"
#include <wchar.h>

static bool visit(Document *d,unsigned index,MeshData *m,bool fill) {
    Json *mesh=element(field(d->root,"meshes"),index);
    Json *list=field(mesh,"primitives");
    for(Json *j=first(list);j && j<list->next;j=j->next)
        if(!primitive(d,j,m,fill,NULL)) return false;
    return m->ni>0;
}
bool decode_gltf(Arena *temp,const wchar_t *path,unsigned index,MeshData *out) {
    Document d;
    MeshData size={0};
    if(!document(temp,path,&d) || !visit(&d,index,&size,false)) return false;
    *out=(MeshData){TAKE(temp,MeshVertex,size.nv),TAKE(temp,unsigned,size.ni),0,0};
    return out->vertices && out->indices && visit(&d,index,out,true);
}
bool decode_model(Arena *temp,const wchar_t *path,MeshData *out) {
    const wchar_t *ext=wcsrchr(path,L'.');
    if(ext && (!_wcsicmp(ext,L".gltf") || !_wcsicmp(ext,L".glb")))
        return decode_gltf(temp,path,0,out);
    return decode_obj(temp,path,out);
}
