#pragma once
#include "s3de.h"
#include <windows.h>

static inline void effects_key(Renderer *r,RenderSettings *s,WPARAM key) {
    RenderSettings base=render_defaults();
    switch(key) {
        case 'B': s->bloom=s->bloom?0:base.bloom; break;
        case 'O': s->occlusion=s->occlusion?0:base.occlusion; break;
        case 'H': s->shadow_softness=s->shadow_softness?0:base.shadow_softness; break;
        case VK_OEM_PLUS: case VK_ADD: s->exposure=fminf(8,s->exposure*1.25f); break;
        case VK_OEM_MINUS: case VK_SUBTRACT: s->exposure=fmaxf(.125f,s->exposure*.8f); break;
        case '0': *s=base; break;
        default: return;
    }
    renderer_settings(r,*s);
}
