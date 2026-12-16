#include "grid.h"
#include "../dx11/internal.h"

Terrain *terrain_create(Arena *a,HeightFn height,void *context) {
    if(!a || !height) return NULL;
    Terrain *t=TAKE(a,Terrain,1);
    if(!t) return NULL;
    memset(t,0,sizeof(*t));
    t->height=height;
    t->context=context;
    terrain_indices(t->indices);
    return t;
}
unsigned terrain_tiles(const Terrain *t) { return t->count; }
unsigned terrain_generated(const Terrain *t) { return t->generated; }
static bool select_leaf(Terrain *t,Vec3 eye,Tile tile,unsigned *total) {
    int half=tile.size/2;
    float dx=fabsf(eye.x-tile.x-half),dz=fabsf(eye.z-tile.z-half);
    if(tile.size>32 && fmaxf(dx,dz)<tile.size*1.35f) {
        for(int i=0;i<4;i++) {
            Tile child={tile.x+(i%2)*half,tile.z+(i/2)*half,half};
            if(!select_leaf(t,eye,child,total)) return false;
        }
        return true;
    }
    if(++*total>MAX_TILES) return false;
    for(unsigned i=0;i<t->count;i++) {
        Resident *p=t->live+i;
        if(!memcmp(&p->tile,&tile,sizeof(tile))) {
            p->keep=true;
            return true;
        }
    }
    t->pending[t->generated++].tile=tile;
    return true;
}
static void retire(Terrain *t,Renderer *r,World *w,unsigned i) {
    Resident old=t->live[i];
    if(t->pooled<MAX_TILES) t->pool[t->pooled++]=old.mesh;
    else release_slot(r,true,old.mesh);
    despawn(w,old.entity);
    t->live[i]=t->live[--t->count];
}
void terrain_clear(Terrain *t,Renderer *r,World *w) {
    while(t->count) retire(t,r,w,t->count-1);
    while(t->pooled) release_slot(r,true,t->pool[--t->pooled]);
}
static unsigned upload(Terrain *t,Renderer *r,const Patch *p) {
    if(!t->pooled) return stream_mesh(r,p->vertices,VERTS,t->indices,INDICES);
    unsigned id=t->pool[t->pooled-1];
    if(!stream_update(r,id,p->vertices,VERTS,INDICES)) return MAX_MESHES;
    t->pooled--;
    return id;
}
bool terrain_stream(Terrain *t,Renderer *r,World *w,Jobs *jobs,Vec3 eye) {
    if(!t || !r || !w || !finite3(eye) || fabsf(eye.x)>1e7f || fabsf(eye.z)>1e7f) return false;
    unsigned total=0;
    t->generated=0;
    for(unsigned i=0;i<t->count;i++) t->live[i].keep=false;
    int x=(int)floorf(eye.x/512),z=(int)floorf(eye.z/512);
    for(int a=-1;a<=1;a++) for(int b=-1;b<=1;b++)
        if(!select_leaf(t,eye,(Tile){(x+a)*512,(z+b)*512,512},&total)) return false;
    for(unsigned i=t->count;i;i--) if(!t->live[i-1].keep) retire(t,r,w,i-1);
    if(!t->generated) return true;
    jobs_run(jobs,terrain_build,t,t->generated);
    for(unsigned i=0;i<t->generated;i++) {
        Patch *p=t->pending+i;
        Tile tile=p->tile;
        float half=tile.size*.5f;
        Entity e=spawn(w,(Vec3){tile.x+half,0,tile.z+half});
        if(!alive(w,e)) return false;
        unsigned mesh=upload(t,r,p);
        if(mesh>=MAX_MESHES) { despawn(w,e); return false; }
        w->mask[e.id]|=BOX;
        w->mesh[e.id]=mesh;
        w->material[e.id].emission=-1;
        t->live[t->count++]=(Resident){tile,e,mesh,true};
    }
    return true;
}
