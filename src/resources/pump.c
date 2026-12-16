#include "internal.h"

static bool publish(Resources *manager,Asset *a,const TaskData *task) {
    const Decoded *decoded=&task->decoded;
    Renderer *r=manager->renderer;
    size_t bytes=a->type==ASSET_TEXTURE?LAYER_BYTES:
        decoded->mesh.nv*sizeof(MeshVertex)+decoded->mesh.ni*sizeof(unsigned);
    if(bytes>a->bytes && !make_room(manager,bytes-a->bytes)) return false;
    if(task->dds.pixels) {
        unsigned id=dds_upload(r,&task->dds,a->slot);
        if(id==MAX_TEXTURES) return false;
        a->slot=id;
    } else if(a->type==ASSET_TEXTURE) {
        if(a->slot) {
            if(!texture_replace(r,a->slot,decoded->pixels)) return false;
        } else {
            unsigned id=texture_upload(r,decoded->pixels);
            if(id==MAX_TEXTURES) return false;
            a->slot=id;
        }
    } else {
        MeshData m=decoded->mesh;
        unsigned id=mesh_upload(r,m.vertices,m.nv,m.indices,m.ni);
        if(id==MAX_MESHES) return false;
        if(a->slot) {
            Mesh old=r->meshes[a->slot];
            r->meshes[a->slot]=r->meshes[id];
            r->meshes[id]=old;
            release_slot(r,true,id);
        } else a->slot=id;
    }
    manager->resident=manager->resident-a->bytes+bytes;
    a->bytes=bytes;
    a->revision++;
    return true;
}
bool resources_pump(Resources *r,bool check) {
    budget_refresh(r);
    if(r->streaming) {
        TaskData *t=&r->task;
        Asset *a=lookup(r,t->handle);
        if(a && a->pending) {
            Dds *d=&t->dds;
            unsigned i=--d->count;
            d->pixels=d->levels[i].pixels;
            d->width=d->levels[i].width;
            d->height=d->levels[i].height;
            d->pitch=d->levels[i].pitch;
            a->failed=!publish(r,a,t);
            a->pending=!a->failed && i>0;
            if(a->pending) return true;
        }
        finish_task(t);
        r->streaming=false;
    }
    if(r->busy) {
        if(WaitForSingleObject(r->done,0)!=WAIT_OBJECT_0) return true;
        TaskData *t=&r->task;
        Asset *a=lookup(r,t->handle);
        if(a) {
            a->stamp=t->request.stamp;
            if(t->success && !a->slot && t->dds.count>1) {
                r->busy=false;
                r->streaming=true;
                return true;
            }
            a->pending=false;
            a->failed=!t->success || !publish(r,a,t);
        }
        finish_task(t);
        r->busy=false;
    }
    for(unsigned n=0;n<r->capacity;n++) {
        unsigned i=r->cursor++;
        if(r->cursor==r->capacity) r->cursor=0;
        Asset *a=&r->entries[i];
        if(!a->refs) continue;
        if(!a->pending && check) {
            FILETIME stamp=file_stamp(a->path);
            a->pending=CompareFileTime(&stamp,&a->stamp)!=0;
        }
        if(!a->pending) continue;
        r->task.request=*a;
        r->task.handle=(Resource){i,a->generation};
        r->busy=true;
        SetEvent(r->wake);
        break;
    }
    return r->busy;
}
bool resources_wait(Resources *r,Resource h,unsigned timeout) {
    ULONGLONG start=GetTickCount64();
    while(resource_state(r,h)==ASSET_LOADING) {
        resources_pump(r,false);
        if(resource_state(r,h)!=ASSET_LOADING) break;
        ULONGLONG elapsed=GetTickCount64()-start;
        if(elapsed>=timeout) return false;
        Sleep(1);
    }
    return resource_state(r,h)==ASSET_READY;
}

bool resource_refresh(Resources *r,Resource h,unsigned timeout) {
    Asset *a=lookup(r,h);
    if(!a) return false;
    ULONGLONG start=GetTickCount64();
    a->pending=true;
    while(a->pending) {
        resources_pump(r,false);
        if(!a->pending) break;
        if(GetTickCount64()-start>=timeout) return false;
        Sleep(1);
    }
    return !a->failed;
}
