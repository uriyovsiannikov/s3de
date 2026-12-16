#include "record.h"
#include <string.h>

static bool restore(World *w,const Record *records,unsigned count,const SceneBindings *bindings) {
    for(unsigned n=0;n<count;n++) {
        const Record *v=&records[n];
        if(!valid_record(v) || w->mask[v->id]) return false;
        unsigned i=v->id;
        w->mask[i]=v->mask;
        w->parent[i]=(Entity){v->parent,0};
        w->local[i]=v->transform;
        w->light[i]=v->light;
        w->box[i]=v->box;
        w->material[i]=v->material;
        w->mesh[i]=v->mesh;
        if(bindings && (v->mask&BOX)) {
            w->mesh[i]=bindings->meshes[v->mesh];
            w->material[i].texture=bindings->textures[v->material.texture];
            if(w->mesh[i]>=MAX_MESHES || w->material[i].texture>=MAX_TEXTURES) return false;
        }
    }
    w->head=CAPACITY;
    for(unsigned n=CAPACITY;n;n--) {
        unsigned i=n-1;
        if(!w->mask[i]) {
            w->next[i]=w->head;
            w->head=i;
        } else if(w->parent[i].id!=CAPACITY) {
            w->parent[i].generation=w->generation[w->parent[i].id];
        }
    }
    return update_transforms(w);
}
bool scene_load(const wchar_t *path,World *w,Camera *camera,const SceneBindings *bindings) {
    if(!w || !camera) return false;
    const Header *h=map_binary(path,S3_SCENE);
    if(!h) return false;
    bool ok=false;
    Arena temp={0};
    const Camera *saved=(const Camera*)(h+1);
    if(h->extra || h->count>CAPACITY || h->bytes!=sizeof(Camera)+h->count*sizeof(Record) ||
       !valid_camera(*saved) || !arena_init(&temp,sizeof(World))) goto done;
    World *next=world_create(&temp);
    for(unsigned i=0;i<CAPACITY;i++) next->generation[i]=w->generation[i]+1;
    if(!restore(next,(const Record*)(saved+1),h->count,bindings)) goto done;
    memcpy(w,next,sizeof(*w));
    *camera=*saved;
    ok=true;
done:
    arena_free(&temp);
    close_binary(h);
    return ok;
}
