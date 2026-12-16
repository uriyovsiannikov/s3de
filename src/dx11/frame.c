#include "internal.h"

bool render(Renderer *r,World *w,Jobs *jobs,Vec3 camera) {
    return render_camera(r,w,jobs,(Camera){.position=camera});
}
bool render_camera(Renderer *r,World *w,Jobs *jobs,Camera camera) {
    double start=cpu_ms();
    r->stats=(FrameStats){0};
    if(!resolution_tick(r) || !diffusion_prepare(r)) return false;
    if(r->outdoors && !sky_prepare(r)) return false;
    if(!update_transforms_parallel(w,jobs) || !instances_reserve(r,w->groups.render_count)) return false;
    r->world=w;
    r->jobs=jobs;
    r->view=view_matrix(camera);
    unsigned n=collect(r,jobs);
    Frame f={.mode={r->mode,r->cull.enabled},.settings=r->settings,.view=r->view,.width=r->width,.height=r->height,.aspect=(float)r->width/r->height};
    Environment e=r->env;
    static const float pattern[4][2]={{-.375f,.125f},{.125f,.375f},{.375f,-.125f},{-.125f,-.375f}};
    Post *p=&r->post;
    if(r->mode || !r->outdoors) p->sequence=0;
    f.previous=p->previous;
    f.mode[3]=p->sequence;
    for(unsigned i=0;i<2;i++) {
        f.jitter[i+2]=p->shift[i];
        p->shift[i]=f.jitter[i]=e.taa && !r->mode?pattern[p->sequence%4][i]:0;
    }
    p->previous=r->view;
    f.mode[2]=r->projection_count;
    memcpy(f.projections,r->projections,r->projection_count*sizeof(Projection));
    f.camera=camera.position;
    f.outdoors=r->outdoors;
    f.sun=r->outdoors?e.sun:(Vec3){.5f,1,-.25f};
    f.time=e.time; f.fog=e.fog; f.clouds=e.clouds; f.rain=e.rain; f.water=e.water_level;
    f.contact_distance=e.contact_distance;
    f.scattering=e.scattering;
    f.wave_height=e.wave_height;
    f.wind=e.wind;
    f.lens=r->lens;
    f.options[0]=e.water; f.options[1]=e.taa;
    f.options[2]=e.auto_exposure; f.options[3]=e.reflections;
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
    if(r->before_ui && !r->before_ui(r,r->ui_context)) return false;
    if(r->overlay && !ui_draw(r)) return false;
    double submitted=cpu_ms();
    r->stats.submit_ms=submitted-gathered;
    bool ok=!r->swap || SUCCEEDED(IDXGISwapChain_Present(r->swap,1,0));
    r->stats.present_ms=cpu_ms()-submitted;
    if(record) record->sample.stats=r->stats;
    return ok;
}

bool renderer_environment(Renderer *r,const Environment *e) {
    if(!r) return false;
    if(e && (!finite3(e->sun) || dot3(e->sun,e->sun)<.0001f ||
        !isfinite(e->time+e->water_level+e->fog) || e->fog<0 ||
        !(e->contact_distance>=0 && e->contact_distance<=3 && e->scattering>=0 && e->scattering<=4 &&
          e->wave_height>=0 && e->wave_height<=.5f && e->wind>=0 && e->wind<=2) ||
        !(e->clouds>=0 && e->clouds<=1 && e->rain>=0 && e->rain<=1))) return false;
    if(e && !sky_prepare(r)) return false;
    if(!e || e->taa!=r->env.taa || e->auto_exposure!=r->env.auto_exposure) r->post.sequence=0;
    r->env=e?*e:(Environment){0};
    r->outdoors=e!=NULL;
    return true;
}

bool renderer_projections(Renderer *r,const Projection *p,unsigned n) {
    if(!r || n>8 || (n && !p)) return false;
    for(unsigned i=0;i<n;i++) {
        Vec3 h=p[i].half;
        if(!finite3(p[i].center) || !finite3(p[i].tint) || !finite3(h) ||
           h.x<=0 || h.y<=0 || h.z<=0 || !(p[i].opacity>=0 && p[i].opacity<=1) ||
           !(p[i].refraction>=0 && p[i].refraction<=1) ||
           p[i].texture>=r->layers || !r->occupied[p[i].texture]) return false;
    }
    if(n) memcpy(r->projections,p,n*sizeof(*p));
    r->projection_count=n;
    return true;
}
