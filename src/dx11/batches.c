#include "internal.h"

#include "s3de/frustum.h"

enum { CHUNK=CAPACITY/16 };
static void gather(void *ctx,unsigned group) {
    Renderer *r=ctx;
    World *w=r->world;
    unsigned first=group*CHUNK,n=0;
    unsigned begin=group*w->groups.render_count/16;
    unsigned end=(group+1)*w->groups.render_count/16;
    for(unsigned row=begin;row<end;row++) {
        unsigned i=w->groups.render_ids[row];
        if(w->mesh[i]>=r->mesh_count || !r->meshes[w->mesh[i]].vertices) continue;
        Box b=w->box[i];
        Transform shape=transform_at((Vec3){0});
        if(b.yaw!=0) shape.rotation=axis_angle((Vec3){0,1,0},b.yaw);
        shape.scale=b.size;
        Affine local;
        if(!affine_local(shape,&local)) continue;
        Affine model=affine_join(w->global[i],local);
        Vec3 center=transform_point(&r->view,model.position);
        float scale=affine_stretch(model);
        float radius=scale*r->meshes[w->mesh[i]].radius;
        unsigned mesh=w->mesh[i];
        float pixels=radius*r->height/(2*fmaxf(center.z,.1f));
        while(r->lod[mesh].below>pixels) mesh=r->lod[mesh].target;
        radius=r->meshes[mesh].radius*scale;
        r->visible[first+n]=in_frustum(center,radius,(float)r->width/r->height);
        r->keys[first+n]=mesh;
        Material mat=w->material[i];
        if(mat.texture>=r->layers || !r->occupied[mat.texture]) mat.texture=0;
        Surface surface=w->surface[i];
        if(!valid_surface(surface)) surface=default_surface();
        if(surface.normal_map>=r->layers || !r->occupied[surface.normal_map]) surface.normal_map=0;
        r->scratch[first+n++]=(Instance){model,b.color,radius,mat,r->orm[mat.texture],surface};
    }
    r->counts[group]=n;
}

unsigned collect(Renderer *r,Jobs *jobs) {
    jobs_run(jobs,gather,r,16);
    unsigned totals[MAX_MESHES]={0},n=0;
    for(unsigned g=0;g<16;g++)
        for(unsigned j=0;j<r->counts[g];j++) totals[r->keys[g*CHUNK+j]]++;
    unsigned tail[MAX_MESHES];
    for(unsigned m=0;m<r->mesh_count;m++) {
        r->start[m]=r->visible_end[m]=n;
        n+=totals[m];
        tail[m]=r->end[m]=n;
    }
    for(unsigned g=0;g<16;g++) {
        for(unsigned j=0;j<r->counts[g];j++) {
            unsigned i=g*CHUNK+j;
            unsigned m=r->keys[i];
            unsigned slot=r->visible[i]?r->visible_end[m]++:--tail[m];
            r->data[slot]=r->scratch[i];
        }
    }
    return n;
}
