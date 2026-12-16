#include "record.h"

bool scene_save(const wchar_t *path,World *w,Camera camera) {
    if(!w || !valid_camera(camera) || !update_transforms(w)) return false;
    Arena temp;
    if(!arena_init(&temp,w->capacity*(sizeof(Record)+sizeof(Body)+sizeof(Surface)))) return false;
    Record *records=TAKE(&temp,Record,w->capacity);
    bool physics=false,surfaces=false;
    unsigned n=0;
    bool ok=false;
    for(unsigned i=0;i<w->capacity;i++) {
        if(!w->mask[i]) continue;
        Record v={.id=i,.parent=w->parent[i].id,.mask=w->mask[i],.transform=w->local[i]};
        if(v.mask&BOX) {
            surfaces=true;
            if(!valid_surface(w->surface[i])) goto done;
            v.mesh=w->mesh[i];
            v.box=w->box[i];
            v.material=w->material[i];
        }
        if(v.mask&LIGHT) v.light=w->light[i];
        if(v.mask&COLLIDER) {
            physics=true;
            if(!valid_body(w->body[i]) ||
               (w->body[i].inverse_mass>0 && v.parent!=UINT32_MAX)) goto done;
        }
        if(!valid_record(&v)) goto done;
        records[n++]=v;
    }
    unsigned bytes=n*sizeof(Record);
    if(physics) {
        Body *bodies=(Body*)(records+n);
        for(unsigned j=0;j<n;j++)
            bodies[j]=(records[j].mask&COLLIDER)?w->body[records[j].id]:(Body){0};
        bytes+=n*sizeof(Body);
    }
    if(surfaces) {
        Surface *data=(Surface*)((unsigned char*)records+bytes);
        for(unsigned j=0;j<n;j++)
            data[j]=(records[j].mask&BOX)?w->surface[records[j].id]:default_surface();
        bytes+=n*sizeof(Surface);
    }
    unsigned flags=WITH_WIDE|(physics?WITH_BODIES:0)|(surfaces?WITH_SURFACES:0);
    ok=write_binary(path,S3_SCENE,n,flags,
                    (Block){&camera,sizeof(camera)},(Block){records,bytes});
done:
    arena_free(&temp);
    return ok;
}
