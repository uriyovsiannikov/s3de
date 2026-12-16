#include "mixer.h"

bool audio_move(Audio *m,unsigned id,Vec3 p,Vec3 velocity) {
    if(!m || !id || !finite3(p) || !finite3(velocity)) return false;
    for(unsigned i=0;i<m->count;i++) if(m->voices[i].id==id) {
        m->voices[i].sound.position=p;
        m->voices[i].sound.velocity=velocity;
        return true;
    }
    return false;
}
void audio_listener(Audio *m,AudioListener listener,const Physics *world) {
    if(!m || !finite3(listener.position) || !finite3(listener.velocity) || !finite3(listener.right)) return;
    Vec3 right=unit3(listener.right);
    for(unsigned i=0;i<m->count;i++) {
        Voice *v=m->voices+i;
        if(!v->id || !v->sound.spatial) continue;
        Vec3 delta=vadd(v->sound.position,vscale(listener.position,-1));
        float distance=sqrtf(dot3(delta,delta));
        Vec3 n=unit3(delta);
        RayHit hit;
        bool blocked=world && distance>.05f && raycast(world,listener.position,n,distance-.05f,&hit);
        v->pan=fmaxf(-1,fminf(1,dot3(right,n)));
        v->volume=(blocked?.3f:1)/(1+.1f*distance*distance);
        v->lowpass=blocked?.12f:1;
        float rate=(343+dot3(listener.velocity,n))/fmaxf(1,343+dot3(v->sound.velocity,n));
        v->pitch=fmaxf(.5f,fminf(2,rate));
    }
}
