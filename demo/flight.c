#include "flight.h"

typedef struct {
    AnimatedModel *model;
    unsigned mesh,id;
    Emitter trail;
} Moth;
static Arena storage;
static Moth pair[2];
static Particles *pool;
static float previous;

static AnimatedModel *load(const wchar_t *path,bool packed) {
    if(!packed) return animation_open(&storage,path);
    const Archive *a=archive_open(path);
    size_t size=0;
    const void *data=archive_extract(a,L"moth.s3rig",&storage,&size);
    AnimatedModel *m=animation_unpack(&storage,data,size);
    archive_close(a);
    return m;
}
bool flight_init(Renderer *r,World *w,const wchar_t *path,bool packed) {
    if(!arena_init(&storage,256*1024)) return false;
    pool=particles_create(&storage,512,73);
    if(!pool) return false;
    for(unsigned i=0;i<2;i++) {
        Moth *b=pair+i;
        b->model=i?animation_instance(&storage,pair[0].model):load(path,packed);
        b->mesh=animation_upload(r,b->model);
        if(b->mesh==MAX_MESHES) return false;
        Entity e=spawn(w,(Vec3){0});
        if(!alive(w,e)) return false;
        b->id=e.id;
        Vec3 tint=i?(Vec3){1,.24f,.06f}:(Vec3){.04f,.78f,1};
        w->mask[e.id]|=BOX;
        w->mesh[e.id]=b->mesh;
        w->box[e.id]=(Box){{.63f,.63f,.63f},0,tint};
        w->material[e.id].emission=.48f;
        w->surface[e.id]=(Surface){.47f,.25f,0,1};
        b->trail=(Emitter){.velocity={0,.18f,0},.color=vscale(tint,5),
            .spread=.46f,.radius=.045f,.lifetime=1.65f,.rate=94};
    }
    previous=-1;
    return flight_frame(r,w,0);
}
static Vec3 position(unsigned i,float t) {
    float a=t*.82f+i*3.14159265f;
    return (Vec3){3.2f*cosf(a-.7f),2.65f+.82f*sinf(1.7f*a),2+1.5f*sinf(a)};
}
bool flight_frame(Renderer *r,World *w,float t) {
    if(!isfinite(t)) return false;
    if(t<previous || t-previous>2) {
        particles_clear(pool);
        previous=t-1.7f;
        for(unsigned i=0;i<2;i++) pair[i].trail.remainder=0;
    }
    float dt=t-previous;
    unsigned steps=(unsigned)ceilf(dt*60);
    for(unsigned k=0;k<steps;k++) {
        float step=dt/steps;
        particles_step(pool,step,(Vec3){0,-.52f,0});
        for(unsigned i=0;i<2;i++) {
            Emitter *trail=&pair[i].trail;
            trail->position=position(i,previous+step*(k+1));
            particles_emit(pool,trail,step);
        }
    }
    for(unsigned i=0;i<2;i++) {
        Moth *b=pair+i;
        if(w->mesh[b->id]!=b->mesh || !(w->mask[b->id]&BOX)) continue;
        w->local[b->id].position=position(i,t);
        w->local[b->id].rotation=axis_angle((Vec3){0,0,1},.28f*sinf(t*2+i*3));
        if(dt && (!animation_pose(b->model,0,t*1.65f+i*.41f,true) ||
                  !animation_gpu(r,b->mesh,b->model))) return false;
    }
    previous=t;
    return particles_submit(r,pool);
}
void flight_free(void) {
    arena_free(&storage);
    pool=NULL;
}
