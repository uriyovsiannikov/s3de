#include "internal.h"
bool renderer_resolution(Renderer *r,const ResolutionPolicy *p) {
    if(!r || (p && !(p->minimum>=.5f && p->minimum<=p->maximum && p->maximum<=1 &&
                      p->target_ms>=0 && p->target_ms<=1000))) return false;
    r->resolution=p?*p:(ResolutionPolicy){0};
    r->scale_frame=r->timer.last.frame;
    return true;
}
float renderer_scale(const Renderer *r) { return r?r->scale:0; }
bool resolution_tick(Renderer *r) {
    ResolutionPolicy policy=r->resolution;
    float scale=1;
    if(r->outdoors && r->env.taa && !r->mode && policy.maximum>0) {
        scale=policy.target_ms?r->scale:policy.maximum;
        Timeline *last=&r->timer.last;
        if(policy.target_ms && last->frame>=r->scale_frame+16) {
            double ms=0;
            for(unsigned i=0;i<PASS_COUNT;i++) ms+=last->gpu[i];
            if(ms>policy.target_ms*1.05) scale-=.0625f;
            else if(ms<policy.target_ms*.8) scale+=.0625f;
            r->scale_frame=last->frame;
        }
        scale=fminf(policy.maximum,fmaxf(scale,policy.minimum));
    }
    if(r->scale==scale) return true;
    unsigned w=(unsigned)ceilf(r->output_w*scale),h=(unsigned)ceilf(r->output_h*scale);
    if(!scene_resize(r,w,h)) return false;
    r->scale=scale;
    return true;
}

bool renderer_lens(Renderer *r,Lens l) {
    if(!r || !(l.focus>=0 && l.focus<=100000 && l.blur_pixels>=0 && l.blur_pixels<=32 &&
        l.shutter_fraction>=0 && l.shutter_fraction<=1 && l.moon_phase>=0 && l.moon_phase<=1)) return false;
    r->lens=l;
    return true;
}
float photographic_exposure(float aperture,float seconds,float iso,float ev) {
    if(!(aperture>0 && seconds>0 && iso>0 && fabsf(ev)<=32)) return 0;
    float gain=exp2f(ev)*seconds*iso/(120*aperture*aperture);
    return isfinite(gain)?gain:0;
}
