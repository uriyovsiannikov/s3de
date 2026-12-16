#include "regions.h"
#include "../dx11/internal.h"
GlobalPoint regions_origin(const Regions *r) { return r->origin; }
Vec3 regions_local(const Regions *r,GlobalPoint p) {
    return (Vec3){(float)(p.x-r->origin.x),(float)(p.y-r->origin.y),(float)(p.z-r->origin.z)};
}
bool regions_busy(const Regions *r) { return r && r->worker.thread; }
static void retire(District d,Renderer *gpu,World *w) {
    if(!d.mesh || d.mesh>=MAX_MESHES) return;
    release_slot(gpu,true,d.mesh);
    despawn(w,d.ground);
    for(unsigned i=0;i<HOMES;i++) despawn(w,d.homes[i]);
}
void regions_clear(Regions *r,Renderer *gpu,World *w) {
    background_join(&r->worker);
    if(r->resident) for(int i=0;i<WINDOW;i++) retire(r->live[i],gpu,w);
    r->resident=false;
}
static bool publish(Regions *r,Renderer *gpu,World *w) {
    District staged[WINDOW]={0};
    bool keep[WINDOW]={0};
    for(int i=0;i<WINDOW;i++) {
        DistrictData *data=r->pending+i;
        District *d=staged+i;
        if(data->reuse>=0) {
            keep[data->reuse]=true;
            *d=r->live[data->reuse];
            continue;
        }
        d->x=r->target.x+(i%3-1)*128;
        d->z=r->target.z+(i/3-1)*128;
        d->mesh=stream_mesh(gpu,data->vertices,DISTRICT_ROW*DISTRICT_ROW,r->indices,CELLS*CELLS*6);
        if(d->mesh>=MAX_MESHES) goto fail;
        Vec3 base=regions_local(r,(GlobalPoint){d->x,0,d->z});
        d->ground=spawn(w,vadd(base,(Vec3){64,0,64}));
        if(!alive(w,d->ground)) goto fail;
        unsigned id=d->ground.id;
        w->mask[id]|=BOX;
        w->mesh[id]=d->mesh;
        w->material[id].emission=-2;
        for(unsigned j=0;j<data->count;j++) {
            Entity e=spawn(w,vadd(base,data->houses[j]));
            if(!alive(w,e)) goto fail;
            d->homes[j]=e;
            w->mask[e.id]|=BOX|COLLIDER;
            w->box[e.id]=(Box){{4,3,3.5f},0,{.53f,.31f,.18f}};
            w->body[e.id].half=w->box[e.id].size;
        }
    }
    if(r->resident) for(int i=0;i<WINDOW;i++) if(!keep[i]) retire(r->live[i],gpu,w);
    Vec3 shift=regions_local(r,r->target);
    for(unsigned i=0;i<w->capacity;i++) if(w->mask[i] && w->parent[i].id==UINT32_MAX)
        w->local[i].position=vadd(w->local[i].position,vscale(shift,-1));
    // Reconstruct from doubles after teleports larger than the local float mantissa.
    for(int i=0;i<WINDOW;i++) if(r->pending[i].reuse<0) {
        District *d=staged+i;
        Vec3 p={(float)(d->x-r->target.x),-(float)r->target.y,(float)(d->z-r->target.z)};
        w->local[d->ground.id].position=vadd(p,(Vec3){64,0,64});
        for(unsigned j=0;j<r->pending[i].count;j++)
            w->local[d->homes[j].id].position=vadd(p,r->pending[i].houses[j]);
    }
    r->origin=r->target;
    memcpy(r->live,staged,sizeof(staged));
    r->resident=true;
    r->dirty=false;
    gpu->post.sequence=0;
    return true;
fail:
    for(int i=0;i<WINDOW;i++) if(r->pending[i].reuse<0) retire(staged[i],gpu,w);
    return false;
}
bool regions_tick(Regions *r,Renderer *gpu,World *w,GlobalPoint eye) {
    if(!r || !gpu || !w || !(fabs(eye.x)<=1e12 && fabs(eye.z)<=1e12 && fabs(eye.y)<=1e12)) return false;
    if(r->worker.thread) return !background_poll(&r->worker) || publish(r,gpu,w);
    GlobalPoint target={floor(eye.x/128)*128,0,floor(eye.z/128)*128};
    if(r->resident && !r->dirty && target.x==r->origin.x && target.z==r->origin.z) return true;
    r->target=target;
    return background_start(&r->worker,districts_generate,r);
}
