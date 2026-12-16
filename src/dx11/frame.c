#include "internal.h"

bool render(Renderer *r,World *w,Jobs *jobs,Vec3 camera) {
    return render_camera(r,w,jobs,(Camera){.position=camera});
}
bool render_camera(Renderer *r,World *w,Jobs *jobs,Camera camera) {
    double start=cpu_ms();
    r->stats=(FrameStats){0};
    if(!update_transforms(w)) return false;
    r->world=w;
    r->view=view_matrix(camera);
    unsigned n=collect(r,jobs);
    Frame f={.mode={r->mode,r->cull.enabled},.settings=r->settings,.view=r->view,.width=r->width,.height=r->height,.aspect=(float)r->width/r->height};
    for(unsigned k=0;k<w->groups.light_count && f.count<MAX_LIGHTS;k++) {
        unsigned i=w->groups.light_ids[k];
        Light l=w->light[i];
        if(l.radius>0) f.lights[f.count++]=(Lamp){transform_point(&r->view,w->global[i].position),l.radius,l.color,0};
    }
    double gathered=cpu_ms();
    r->stats.gather_ms=gathered-start;
    r->stats.submitted=n;
    for(unsigned i=0;i<POPULATIONS;i++) r->stats.submitted+=r->populations.slots[i].count;
    r->stats.lights=f.count;
    for(unsigned i=0;i<r->mesh_count;i++) r->stats.visible+=r->visible_end[i]-r->start[i];
    CTX(UpdateSubresource,(ID3D11Resource*)r->frame,0,NULL,&f,0,0);
    D3D11_BOX range={0,0,0,n*sizeof(Instance),1,1};
    if(n) CTX(UpdateSubresource,(ID3D11Resource*)r->instances,0,&range,r->data,0,0);
    Sample *record=graph_execute(r);
    if(r->overlay && !ui_draw(r)) return false;
    double submitted=cpu_ms();
    r->stats.submit_ms=submitted-gathered;
    bool ok=!r->swap || SUCCEEDED(IDXGISwapChain_Present(r->swap,1,0));
    r->stats.present_ms=cpu_ms()-submitted;
    if(record) record->sample.stats=r->stats;
    return ok;
}
