#include "record.h"
#include <string.h>

static bool restore(World *w,const Record *records,unsigned count,const Body *bodies,
                    bool wide,const Surface *surfaces,const SceneBindings *bindings) {
    for(unsigned n=0;n<count;n++) {
        Record decoded=records[n];
        if(!wide && decoded.parent==CAPACITY) decoded.parent=UINT32_MAX;
        const Record *v=&decoded;
        if(!valid_record(v) || w->mask[v->id]) return false;
        unsigned i=v->id;
        if(v->mask&COLLIDER) {
            if(!bodies || !valid_body(bodies[n]) ||
               (bodies[n].inverse_mass>0 && v->parent!=UINT32_MAX)) return false;
            w->body[i]=bodies[n];
        } else w->body[i]=(Body){.half={1,1,1}};
        w->mask[i]=v->mask;
        w->parent[i]=(Entity){v->parent,0};
        w->local[i]=v->transform;
        w->light[i]=v->light;
        w->box[i]=v->box;
        w->material[i]=v->material;
        w->surface[i]=surfaces?surfaces[n]:default_surface();
        if(!valid_surface(w->surface[i])) return false;
        w->mesh[i]=v->mesh;
        if(bindings && (v->mask&BOX)) {
            unsigned normal=w->surface[i].normal_map;
            if(normal) w->surface[i].normal_map=bindings->textures[normal];
            if(!valid_surface(w->surface[i])) return false;
            w->mesh[i]=bindings->meshes[v->mesh];
            w->material[i].texture=bindings->textures[v->material.texture];
            if(w->mesh[i]>=MAX_MESHES || w->material[i].texture>=MAX_TEXTURES) return false;
        }
    }
    w->head=UINT32_MAX;
    for(unsigned n=w->capacity;n;n--) {
        unsigned i=n-1;
        if(!w->mask[i]) {
            w->next[i]=w->head;
            w->head=i;
        } else if(w->parent[i].id!=UINT32_MAX) {
            if(w->parent[i].id>=w->capacity) return false;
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
    bool physics=h->extra&WITH_BODIES,surface=h->extra&WITH_SURFACES;
    size_t stride=sizeof(Record)+(physics?sizeof(Body):0)+(surface?sizeof(Surface):0);
    if(h->extra>(WITH_BODIES|WITH_SURFACES|WITH_WIDE) || h->count>w->limit || h->bytes!=sizeof(Camera)+h->count*stride ||
       !valid_camera(*saved) || !arena_init(&temp,sizeof(World))) goto done;
    const Record *records=(const Record*)(saved+1);
    unsigned need=w->capacity;
    for(unsigned i=0;i<h->count;i++) {
        if(records[i].id>=w->limit) goto done;
        if(records[i].id>=need) need=records[i].id+1;
    }
    World *next=world_create_limit(&temp,w->limit);
    if(!next || !world_reserve(next,need)) goto done;
    for(unsigned i=0;i<w->capacity;i++) next->generation[i]=w->generation[i]+1;
    const Body *bodies=physics?(const Body*)(records+h->count):NULL;
    const void *tail=physics?(const void*)(bodies+h->count):(const void*)(records+h->count);
    if(!restore(next,records,h->count,bodies,h->extra&WITH_WIDE,surface?tail:NULL,bindings)) goto done;
    if(!world_copy(w,next)) goto done;
    *camera=*saved;
    ok=true;
done:
    arena_free(&temp);
    close_binary(h);
    return ok;
}
