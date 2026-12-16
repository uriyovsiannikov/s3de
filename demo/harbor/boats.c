#include "harbor.h"
static unsigned sail_mesh(Renderer *r) {
    MeshVertex v[2*10];
    unsigned idx[48],n=0;
    for(unsigned side=0;side<2;side++) for(unsigned i=0;i<5;i++) {
        float t=i*.25f;
        unsigned a=10*side+2*i;
        Vec3 normal=vscale(unit3((Vec3){.5f-t,.04f,1}),side?-1:1);
        v[a]=(MeshVertex){{t*1.14f,.72f+t*.18f,.18f*sinf(t*3.14159f)},normal,t,0};
        v[a+1]=(MeshVertex){{t*1.14f,3.54f-t*2.61f,.18f*sinf(t*3.14159f)},normal,t,1};
        if(i==4) continue;
        idx[n++]=a; idx[n++]=a+2-side; idx[n++]=a+1+side;
        idx[n++]=a+1; idx[n++]=a+2+side; idx[n++]=a+3-side;
    }
    return mesh_upload(r,v,20,idx,n);
}
static unsigned hull_mesh(Renderer *r) {
    MeshVertex v[24];
    unsigned idx[48],n=0;
    for(int i=0;i<8;i++) {
        float a=i*.78539816f,x=sinf(a),z=cosf(a);
        Vec3 normal=unit3((Vec3){x,-.32f,z});
        v[i]=(MeshVertex){{x*.38f,-.32f,z},normal,0,0};
        v[i+8]=(MeshVertex){{x*.67f,.33f,z*1.52f},normal,1,0};
        unsigned next=(i+1)%8;
        idx[n++]=i; idx[n++]=next; idx[n++]=i+8;
        idx[n++]=next; idx[n++]=next+8; idx[n++]=i+8;
    }
    return mesh_upload(r,v,16,idx,n);
}
static bool child(World *w,Entity root,Vec3 p,Vec3 size,Vec3 color,unsigned mesh) {
    Entity e=spawn(w,p);
    if(!set_parent(w,e,root)) return false;
    w->mask[e.id]|=BOX;
    w->mesh[e.id]=mesh;
    w->box[e.id]=(Box){size,0,color};
    return true;
}
bool harbor_boats(Harbor *h) {
    World *w=h->world;
    unsigned sail=sail_mesh(h->gpu),hull=hull_mesh(h->gpu);
    if(sail==MAX_MESHES || hull==MAX_MESHES) return false;
    Vec3 iron={.038f,.064f,.084f},red={.73f,.075f,.024f},ivory={.94f,.84f,.62f};
    for(unsigned i=0;i<FLOATS;i++) {
        Vec3 p={24.3f+2.35f*(i%3),.25f,28+7.f*(i/3)+1.4f*(i%3)};
        Entity root=spawn(w,p);
        h->boats[i]=root;
        Convex shape={.type=SHAPE_BOX,.half={.62f,.32f,1.36f},.center=p,
                      .rotation=axis_angle((Vec3){0,1,0},.25f*sinf(i*2.4f))};
        if(!rigid_init(h->hulls+i,shape,480,(PhysicalMaterial){.5f,0})) return false;
        w->mask[root.id]|=BOX;
        w->mesh[root.id]=hull;
        w->box[root.id].color=i%2?red:iron;
        if(!child(w,root,(Vec3){0,1.85f,0},(Vec3){.037f,1.82f,.037f},iron,0) ||
           !child(w,root,(Vec3){0,.26f,0},(Vec3){.47f,.055f,1.04f},ivory,0) ||
           !child(w,root,(Vec3){.21f,3.55f,0},(Vec3){.21f,.09f,.02f},red,0) ||
           !child(w,root,(Vec3){0},(Vec3){1,1,1},i%3?ivory:red,sail)) return false;
    }
    return true;
}
