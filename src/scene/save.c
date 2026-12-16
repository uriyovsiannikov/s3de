#include "record.h"

bool scene_save(const wchar_t *path,World *w,Camera camera) {
    if(!w || !valid_camera(camera) || !update_transforms(w)) return false;
    Arena temp;
    if(!arena_init(&temp,CAPACITY*sizeof(Record))) return false;
    Record *records=TAKE(&temp,Record,CAPACITY);
    unsigned n=0;
    bool ok=false;
    for(unsigned i=0;i<CAPACITY;i++) {
        if(!w->mask[i]) continue;
        Record v={.id=i,.parent=w->parent[i].id,.mask=w->mask[i],.transform=w->local[i]};
        if(v.mask&BOX) {
            v.mesh=w->mesh[i];
            v.box=w->box[i];
            v.material=w->material[i];
        }
        if(v.mask&LIGHT) v.light=w->light[i];
        if(!valid_record(&v)) goto done;
        records[n++]=v;
    }
    ok=write_binary(path,S3_SCENE,n,0,(Block){&camera,sizeof(camera)},
                    (Block){records,n*sizeof(Record)});
done:
    arena_free(&temp);
    return ok;
}
